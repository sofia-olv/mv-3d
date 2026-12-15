// СЦЕНА: трёхмерная модель молекулы средствами VTK.
//
// VTK живёт в собственном дочернем окне внутри главного окна программы и
// сама отвечает за мышь: перетаскивание вращает модель, колесо приближает.
// Шары и связи рисует готовый класс VTK vtkMoleculeMapper: ему достаточно
// знать, где стоят атомы, какие это элементы и кто с кем связан.

#ifndef APP_SCENE_H_
#define APP_SCENE_H_

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <vector>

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

  vtkNew<vtkRenderer> renderer_;  // сцена: модель, камера, свет, фон
  vtkNew<vtkRenderWindow> window_;
  vtkNew<vtkRenderWindowInteractor> interactor_;

  chem::Analysis analysis_;
  // Порядковые номера атомов: по ним VTK выбирает цвет и размер шара.
  std::vector<int> atom_numbers_;
};

}  // namespace molview

#endif  // APP_SCENE_H_
