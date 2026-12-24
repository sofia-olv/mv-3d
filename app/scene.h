// СЦЕНА: трёхмерная модель молекулы средствами VTK.
//
// VTK живёт в собственном дочернем окне внутри главного окна программы и
// сама отвечает за мышь: перетаскивание вращает модель, колесо приближает.
//
// Что рисуется:
//   * шары и связи — готовый класс VTK vtkMoleculeMapper;
//   * облака неподелённых пар — полупрозрачные сферы с двумя электронами.
// Облака собраны из простых фигур VTK по схеме: источник (форма) → маппер
// (переводит форму в треугольники) → актор (ставит её в сцену: где, какого
// цвета, насколько прозрачна).

#ifndef APP_SCENE_H_
#define APP_SCENE_H_

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <vector>

#include <vtkActor.h>
#include <vtkAlgorithmOutput.h>
#include <vtkNew.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkRenderer.h>

#include "chem/api.h"

namespace molview {

class Scene {
 public:
  Scene() = default;
  Scene(const Scene&) = delete;
  Scene& operator=(const Scene&) = delete;

  // Встроить окно VTK в окно Windows.
  void Create(HWND parent);

  // Поставить окно VTK в прямоугольник главного окна.
  void Place(int left, int top, int width, int height);

  // Показать новую молекулу и навести на неё камеру.
  void Show(const chem::Tables& tables, const chem::Analysis& analysis);

 private:
  void Rebuild();
  void AimCamera();
  void AddMolecule();
  void AddLonePairs();
  void AddSphere(const chem::Vec3& center, double radius, const double color[3],
                 double opacity);
  vtkActor* AddShape(vtkAlgorithmOutput* shape, const double color[3],
                     double opacity);

  vtkNew<vtkRenderer> renderer_;  // сцена: модель, камера, свет, фон
  vtkNew<vtkRenderWindow> window_;
  vtkNew<vtkRenderWindowInteractor> interactor_;

  chem::Analysis analysis_;
  // Порядковые номера атомов: по ним VTK выбирает цвет и размер шара.
  std::vector<int> atom_numbers_;
};

}  // namespace molview

#endif  // APP_SCENE_H_
