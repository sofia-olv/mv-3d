// Точка входа программы «Строение молекул».
//
// Здесь только подготовка: прочитать таблицы и открыть окно. Вся работа идёт
// в MainWindow (window.cc) и Scene (scene.cc), а химия — в ядре, которое
// программа видит только через chem/api.h.

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <commctrl.h>

#include <string>

#include "app/utf.h"
#include "app/window.h"
#include "chem/api.h"

namespace {

// Каталог, где лежит сама программа: data ищется рядом с ней.
std::string ProgramFolder() {
  wchar_t path[MAX_PATH] = {};
  GetModuleFileNameW(nullptr, path, MAX_PATH);
  std::wstring folder(path);
  folder = folder.substr(0, folder.find_last_of(L"\\/"));
  return molview::ToUtf8(folder);
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE /*previous*/,
                    PWSTR /*command_line*/, int show_command) {
  // Программа сама учитывает масштаб экрана — пусть Windows её не
  // растягивает, иначе на мониторах с масштабом 150% всё будет размытым.
  SetProcessDPIAware();
  INITCOMMONCONTROLSEX controls = {sizeof(controls), ICC_STANDARD_CLASSES};
  InitCommonControlsEx(&controls);

  chem::Tables tables;
  std::string error;
  if (!chem::LoadTables(ProgramFolder(), tables, error)) {
    MessageBoxW(nullptr, molview::ToWide(error).c_str(), L"Строение молекул",
                MB_ICONERROR);
    return 1;
  }
  molview::MainWindow window;
  if (!window.Create(instance, tables, show_command)) return 1;
  return window.Run();
}
