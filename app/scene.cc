#include "app/scene.h"

#include <cstdint>
#include <vector>

#include <vtkActor.h>
#include <vtkMolecule.h>
#include <vtkMoleculeMapper.h>

namespace molview {

void Scene::Create(HWND parent) {
  window_->SetParentId(parent);
  window_->SetMultiSamples(8);  // сглаживание краёв
  window_->AddRenderer(renderer_);

  renderer_->GradientBackgroundOn();
  renderer_->SetBackground(0.09, 0.11, 0.16);   // снизу
  renderer_->SetBackground2(0.22, 0.26, 0.34);  // сверху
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
  Rebuild();
  // камера сама отходит так, чтобы в кадр попало всё, что есть в сцене
  renderer_->ResetCamera();
  window_->Render();
}

// Убрать из сцены всё и собрать заново по текущей молекуле.
void Scene::Rebuild() {
  renderer_->RemoveAllViewProps();
  AddMolecule();
}

// Шары и связи: переносим атомы и связи в vtkMolecule, остальное делает
// VTK.
void Scene::AddMolecule() {
  vtkNew<vtkMolecule> molecule;
  for (std::size_t k = 0; k < analysis_.atoms.size(); ++k) {
    const chem::Vec3& position = analysis_.atoms[k].position;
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

}  // namespace molview
