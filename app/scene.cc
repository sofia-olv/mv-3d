#include "app/scene.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include <vtkActor.h>
#include <vtkCamera.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkMolecule.h>
#include <vtkMoleculeMapper.h>
#include <vtkObjectFactory.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkSphereSource.h>

namespace molview {

namespace {

using chem::Vec3;

// Цвета в долях единицы: красный, зелёный, синий.
constexpr double kPairColor[3] = {0.45, 0.72, 1.00};
constexpr double kElectronColor[3] = {1.00, 1.00, 1.00};

// Стиль мыши: вращение, приближение и сдвиг — как у стандартного
// vtkInteractorStyleTrackballCamera, но без клавиш. Стандартный стиль по
// клавише «q» или «e» закрывает программу, а «w» делает модель
// проволочной — в программе с полем ввода это ловушка.
class QuietStyle : public vtkInteractorStyleTrackballCamera {
 public:
  static QuietStyle* New();
  vtkTypeMacro(QuietStyle, vtkInteractorStyleTrackballCamera);
  void OnChar() override {}
};
vtkStandardNewMacro(QuietStyle);

// Любой единичный вектор, перпендикулярный direction.
Vec3 Perpendicular(const Vec3& direction) {
  const Vec3 helper =
      std::fabs(direction.z) < 0.9 ? Vec3{0, 0, 1} : Vec3{1, 0, 0};
  return chem::Normalize(chem::Cross(direction, helper));
}

}  // namespace

void Scene::Create(HWND parent) {
  window_->SetParentId(parent);
  window_->SetMultiSamples(8);  // сглаживание краёв
  window_->AddRenderer(renderer_);

  renderer_->GradientBackgroundOn();
  renderer_->SetBackground(0.09, 0.11, 0.16);   // снизу
  renderer_->SetBackground2(0.22, 0.26, 0.34);  // сверху

  vtkNew<QuietStyle> style;
  interactor_->SetInteractorStyle(style);
  interactor_->SetRenderWindow(window_);
  // Start() не вызываем: он забрал бы себе цикл сообщений, а он уже есть у
  // главного окна. Initialize() только подключает мышь к окну VTK.
  interactor_->Initialize();
}

void Scene::Place(int left, int top, int width, int height) {
  window_->SetPosition(left, top);
  window_->SetSize(width, height);
  window_->Render();
}

void Scene::Show(const chem::Tables& tables, const chem::Analysis& analysis) {
  analysis_ = analysis;
  atom_numbers_.clear();
  for (const chem::Atom& atom : analysis.atoms) {
    const chem::ElementInfo* element = chem::FindElement(tables, atom.element);
    atom_numbers_.push_back(element != nullptr ? element->atomic_number : 1);
  }
  AimCamera();
  Rebuild();
  window_->Render();
}

// Камера чуть сбоку и сверху: строго спереди объёмные молекулы выглядят
// плоскими, а две неподелённые пары воды сливаются в одно облако.
// Расстояние подбирается по самой молекуле: кадр — шар, в который она
// помещается вместе с облаками и лепестками.
void Scene::AimCamera() {
  double reach = 0;
  for (const chem::Atom& atom : analysis_.atoms) {
    reach = std::max(reach, chem::Length(atom.position));
  }
  reach += 0.9;  // радиус шара и облака снаружи крайнего атома

  vtkCamera* camera = renderer_->GetActiveCamera();
  camera->SetPosition(0, 0, 1);
  camera->SetFocalPoint(0, 0, 0);
  camera->SetViewUp(0, 1, 0);
  camera->Azimuth(25);
  camera->Elevation(12);
  camera->OrthogonalizeViewUp();
  renderer_->ResetCamera(-reach, reach, -reach, reach, -reach, reach);
  // ResetCamera вписывает в кадр шар вокруг куба, а он в √3 раза больше
  // самой молекулы — приближаемся обратно
  camera->Zoom(1.6);
}

// Убрать из сцены всё и собрать заново по текущей молекуле.
void Scene::Rebuild() {
  renderer_->RemoveAllViewProps();
  AddMolecule();
  AddLonePairs();
}

// Шары и связи: переносим атомы и связи в vtkMolecule, остальное делает
// VTK.
void Scene::AddMolecule() {
  vtkNew<vtkMolecule> molecule;
  for (std::size_t k = 0; k < analysis_.atoms.size(); ++k) {
    const Vec3& position = analysis_.atoms[k].position;
    molecule->AppendAtom(static_cast<uint16_t>(atom_numbers_[k]), position.x,
                         position.y, position.z);
  }
  for (const chem::Bond& bond : analysis_.bonds) {
    molecule->AppendBond(bond.first_atom, bond.second_atom,
                         static_cast<uint16_t>(bond.order));
  }

  vtkNew<vtkMoleculeMapper> mapper;
  mapper->SetInputData(molecule);
  mapper->UseBallAndStickSettings();
  mapper->SetAtomicRadiusScaleFactor(0.3f);
  mapper->SetBondRadius(0.075f);

  vtkNew<vtkActor> actor;
  actor->SetMapper(mapper);
  renderer_->AddActor(actor);
}

// Облако пары — полупрозрачная сфера, внутри два электрона.
void Scene::AddLonePairs() {
  for (const Vec3& direction : analysis_.lone_pair_dirs) {
    const Vec3 center = direction * 0.85;
    const Vec3 side = Perpendicular(direction) * 0.11;
    AddSphere(center, 0.30, kPairColor, 0.45);
    AddSphere(center + side, 0.05, kElectronColor, 1.0);
    AddSphere(center - side, 0.05, kElectronColor, 1.0);
  }
}

void Scene::AddSphere(const Vec3& center, double radius, const double color[3],
                      double opacity) {
  vtkNew<vtkSphereSource> sphere;
  sphere->SetCenter(center.x, center.y, center.z);
  sphere->SetRadius(radius);
  sphere->SetThetaResolution(32);
  sphere->SetPhiResolution(32);
  AddShape(sphere->GetOutputPort(), color, opacity);
}

// Последние два звена схемы «источник → маппер → актор»: форма с выхода
// источника получает цвет и прозрачность и ставится в сцену. Актор
// возвращается, чтобы можно было донастроить его.
vtkActor* Scene::AddShape(vtkAlgorithmOutput* shape, const double color[3],
                          double opacity) {
  vtkNew<vtkPolyDataMapper> mapper;
  mapper->SetInputConnection(shape);
  vtkNew<vtkActor> actor;
  actor->SetMapper(mapper);
  actor->GetProperty()->SetColor(color[0], color[1], color[2]);
  actor->GetProperty()->SetOpacity(opacity);
  renderer_->AddActor(actor);
  return actor.Get();  // актор держит сцена: он живёт и после выхода
}

}  // namespace molview
