// Пробная программа 2: красный шар на тёмном фоне. Если окно открылось и
// шар поворачивается мышью, библиотека VTK установлена правильно.
//
// Любая фигура в VTK строится по одной схеме:
//   источник (форма) → маппер (переводит форму в треугольники)
//   → актор (ставит фигуру в сцену: где, какого цвета).

#include <vtkActor.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkNew.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderWindow.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkRenderer.h>
#include <vtkSmartPointer.h>
#include <vtkSphereSource.h>

namespace {

// Шар радиусом 1 в начале координат, красного цвета.
vtkSmartPointer<vtkActor> MakeSphere() {
  vtkNew<vtkSphereSource> sphere;
  sphere->SetRadius(1.0);
  sphere->SetThetaResolution(48);  // чем больше, тем глаже поверхность
  sphere->SetPhiResolution(48);

  vtkNew<vtkPolyDataMapper> mapper;
  mapper->SetInputConnection(sphere->GetOutputPort());

  auto actor = vtkSmartPointer<vtkActor>::New();
  actor->SetMapper(mapper);
  actor->GetProperty()->SetColor(0.9, 0.2, 0.2);
  return actor;
}

}  // namespace

int main() {
  vtkNew<vtkRenderer> renderer;  // сцена
  renderer->AddActor(MakeSphere());
  renderer->SetBackground(0.10, 0.12, 0.16);

  vtkNew<vtkRenderWindow> window;
  window->AddRenderer(renderer);
  window->SetSize(600, 600);
  window->SetWindowName("VTK");

  // Перетаскивание мышью поворачивает камеру вокруг шара, колесо приближает.
  vtkNew<vtkRenderWindowInteractor> interactor;
  vtkNew<vtkInteractorStyleTrackballCamera> style;
  interactor->SetInteractorStyle(style);
  interactor->SetRenderWindow(window);

  window->Render();
  interactor->Start();  // ждёт действий пользователя, пока окно не закроют
  return 0;
}
