// ГЛАВНОЕ ОКНО: слева — ввод, список молекул, переключатели и текст
// разбора, справа — сцена VTK. Всё слева — стандартные
// элементы Windows (поле ввода, кнопка, список, флажки), рисует их сама
// Windows.

#ifndef APP_WINDOW_H_
#define APP_WINDOW_H_

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "app/scene.h"
#include "chem/api.h"

namespace molview {

class MainWindow {
 public:
  MainWindow() = default;
  MainWindow(const MainWindow&) = delete;
  MainWindow& operator=(const MainWindow&) = delete;

  // Создать окно. Таблицы должны жить, пока живёт окно.
  bool Create(HINSTANCE instance, const chem::Tables& tables, int show_command);

  // Цикл сообщений: работает, пока окно не закроют.
  int Run();

 private:
  static LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wparam,
                                     LPARAM lparam);
  LRESULT Handle(UINT message, WPARAM wparam, LPARAM lparam);

  void CreateControls();
  HWND AddControl(const wchar_t* type, const wchar_t* text, DWORD style,
                  int control_id);
  void FillList();
  void Layout(int width, int height);
  void OnCommand(int control_id, int notification);

  void ShowQuery();
  void Select(const chem::MoleculeEntry& molecule);
  void ShowMolecule(const chem::MoleculeEntry& molecule);

  // Размер в пикселях с учётом масштаба экрана: Pixels(10) при 150% даёт 15.
  int Pixels(int size) const;

  const chem::Tables* tables_ = nullptr;
  HINSTANCE instance_ = nullptr;
  HWND hwnd_ = nullptr;
  HWND input_ = nullptr;
  HWND button_ = nullptr;
  HWND list_ = nullptr;
  HWND pairs_box_ = nullptr;
  HWND orbitals_box_ = nullptr;
  HWND angles_box_ = nullptr;
  HWND text_ = nullptr;
  HFONT font_ = nullptr;
  double scale_ = 1.0;
  Scene scene_;
};

}  // namespace molview

#endif  // APP_WINDOW_H_
