#include "app/window.h"

#include <commctrl.h>

#include <string>

#include "app/report.h"
#include "app/utf.h"

namespace molview {

namespace {

const wchar_t kWindowClass[] = L"MolviewWindow";

// Номера элементов окна: по ним WM_COMMAND сообщает, кто его прислал.
// Кнопке дан номер IDOK — тогда Enter в поле ввода нажимает и её.
constexpr int kListId = 101;
constexpr int kPairsId = 102;
constexpr int kOrbitalsId = 103;
constexpr int kAnglesId = 104;

constexpr int kPanelWidth = 380;  // ширина левой колонки при масштабе 100%
constexpr int kListHeight = 250;

// Где поле разбора может перенести строку: только на пробеле. Без этой
// функции Windows при английских региональных настройках считает русские
// буквы «не буквами» и рвёт слова посередине: «располо-жены».
int CALLBACK BreakAtSpaces(LPWSTR text, int position, int length, int action) {
  const auto is_space = [&](int index) {
    return text[index] == L' ' || text[index] == L'\r' || text[index] == L'\n';
  };
  if (action == WB_ISDELIMITER) return is_space(position);
  if (action == WB_LEFT) {
    while (position > 0 && is_space(position - 1)) --position;   // пробелы
    while (position > 0 && !is_space(position - 1)) --position;  // слово
    return position;
  }
  while (position < length && !is_space(position)) ++position;  // WB_RIGHT
  return position;
}

}  // namespace

bool MainWindow::Create(HINSTANCE instance, const chem::Tables& tables,
                        int show_command) {
  instance_ = instance;
  tables_ = &tables;
  HDC screen = GetDC(nullptr);
  scale_ = GetDeviceCaps(screen, LOGPIXELSX) / 96.0;
  ReleaseDC(nullptr, screen);

  WNDCLASSEXW window_class = {};
  window_class.cbSize = sizeof(window_class);
  window_class.lpfnWndProc = WindowProc;
  window_class.hInstance = instance_;
  window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  window_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
  window_class.lpszClassName = kWindowClass;
  RegisterClassExW(&window_class);

  // последний параметр — указатель на этот объект: его подхватит WindowProc
  hwnd_ = CreateWindowExW(0, kWindowClass, L"Строение молекул",
                          WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT,
                          CW_USEDEFAULT, Pixels(1280), Pixels(860), nullptr,
                          nullptr, instance_, this);
  if (hwnd_ == nullptr) return false;
  ShowWindow(hwnd_, show_command);
  UpdateWindow(hwnd_);
  return true;
}

int MainWindow::Run() {
  MSG message;
  while (GetMessageW(&message, nullptr, 0, 0) > 0) {
    // IsDialogMessage даёт окну повадки диалога: Tab переходит между
    // элементами, а Enter нажимает кнопку с номером IDOK
    if (!IsDialogMessageW(hwnd_, &message)) {
      TranslateMessage(&message);
      DispatchMessageW(&message);
    }
  }
  return static_cast<int>(message.wParam);
}

// Windows вызывает статическую функцию и ничего не знает об объекте
// MainWindow. Поэтому при создании окна указатель на объект кладётся в само
// окно (GWLP_USERDATA), а дальше достаётся оттуда.
LRESULT CALLBACK MainWindow::WindowProc(HWND hwnd, UINT message, WPARAM wparam,
                                        LPARAM lparam) {
  if (message == WM_NCCREATE) {
    auto* create = reinterpret_cast<CREATESTRUCTW*>(lparam);
    auto* self = static_cast<MainWindow*>(create->lpCreateParams);
    self->hwnd_ = hwnd;
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
  }
  auto* self =
      reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
  if (self == nullptr) return DefWindowProcW(hwnd, message, wparam, lparam);
  return self->Handle(message, wparam, lparam);
}

LRESULT MainWindow::Handle(UINT message, WPARAM wparam, LPARAM lparam) {
  switch (message) {
    case WM_CREATE:
      CreateControls();
      scene_.Create(hwnd_);
      FillList();
      return 0;
    case WM_SIZE:
      Layout(LOWORD(lparam), HIWORD(lparam));
      return 0;
    case WM_COMMAND:
      OnCommand(LOWORD(wparam), HIWORD(wparam));
      return 0;
    case WM_GETMINMAXINFO:
      reinterpret_cast<MINMAXINFO*>(lparam)->ptMinTrackSize =
          POINT{Pixels(900), Pixels(600)};
      return 0;
    case WM_DESTROY:
      DeleteObject(font_);
      PostQuitMessage(0);
      return 0;
    default:
      return DefWindowProcW(hwnd_, message, wparam, lparam);
  }
}

HWND MainWindow::AddControl(const wchar_t* type, const wchar_t* text,
                            DWORD style, int control_id) {
  HWND control = CreateWindowExW(
      0, type, text, WS_CHILD | WS_VISIBLE | style, 0, 0, 0, 0, hwnd_,
      reinterpret_cast<HMENU>(static_cast<INT_PTR>(control_id)), instance_,
      nullptr);
  SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font_), TRUE);
  return control;
}

void MainWindow::CreateControls() {
  font_ = CreateFontW(-Pixels(15), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                      DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                      CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
  const DWORD tab = WS_TABSTOP;
  input_ = AddControl(L"EDIT", L"", WS_BORDER | tab | ES_AUTOHSCROLL, 0);
  button_ = AddControl(L"BUTTON", L"Показать", tab | BS_DEFPUSHBUTTON, IDOK);
  list_ = AddControl(L"LISTBOX", L"", WS_BORDER | tab | WS_VSCROLL | LBS_NOTIFY,
                     kListId);
  pairs_box_ = AddControl(L"BUTTON", L"Неподелённые пары",
                          tab | BS_AUTOCHECKBOX, kPairsId);
  orbitals_box_ = AddControl(L"BUTTON", L"Гибридные орбитали",
                             tab | BS_AUTOCHECKBOX, kOrbitalsId);
  angles_box_ = AddControl(L"BUTTON", L"Валентные углы", tab | BS_AUTOCHECKBOX,
                           kAnglesId);
  text_ = AddControl(L"EDIT", L"",
                     WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_READONLY, 0);

  SendMessageW(pairs_box_, BM_SETCHECK, BST_CHECKED, 0);
  SendMessageW(angles_box_, BM_SETCHECK, BST_CHECKED, 0);
  SendMessageW(input_, EM_SETCUEBANNER, TRUE,
               reinterpret_cast<LPARAM>(L"Формула или название"));
  SendMessageW(text_, EM_SETWORDBREAKPROC, 0,
               reinterpret_cast<LPARAM>(BreakAtSpaces));
}

// Список молекул из таблицы. При запуске показана вода — на ней видно всё
// сразу.
void MainWindow::FillList() {
  for (const chem::MoleculeEntry& molecule : tables_->molecules) {
    chem::Analysis analysis;
    std::string error;
    const bool ok = chem::Analyze(*tables_, molecule, analysis, error);
    const std::string item = molecule.name + "   " +
                             (ok ? analysis.formula_pretty : molecule.formula);
    SendMessageW(list_, LB_ADDSTRING, 0,
                 reinterpret_cast<LPARAM>(ToWide(item).c_str()));
  }
  const chem::MoleculeEntry* first = chem::FindMolecule(*tables_, "H2O");
  if (first == nullptr && !tables_->molecules.empty()) {
    first = &tables_->molecules[0];
  }
  if (first != nullptr) Select(*first);
}

// Выделить молекулу в списке и показать её.
void MainWindow::Select(const chem::MoleculeEntry& molecule) {
  const auto index = &molecule - tables_->molecules.data();
  SendMessageW(list_, LB_SETCURSEL, static_cast<WPARAM>(index), 0);
  ShowMolecule(molecule);
}

// Раскладка: левая колонка сверху вниз, сцена — всё остальное.
void MainWindow::Layout(int width, int height) {
  const int gap = Pixels(10);
  const int panel = Pixels(kPanelWidth);
  const int row = Pixels(30);
  int top = gap;
  MoveWindow(input_, gap, top, panel - Pixels(110), row, TRUE);
  MoveWindow(button_, gap + panel - Pixels(100), top, Pixels(100), row, TRUE);
  top += row + gap;
  MoveWindow(list_, gap, top, panel, Pixels(kListHeight), TRUE);
  // пока у списка не было высоты, выделенная строка могла оказаться за
  // краем — выделяем её ещё раз, и список прокрутится к ней
  SendMessageW(list_, LB_SETCURSEL, SendMessageW(list_, LB_GETCURSEL, 0, 0), 0);
  top += Pixels(kListHeight) + gap;
  for (HWND box : {pairs_box_, orbitals_box_, angles_box_}) {
    MoveWindow(box, gap, top, panel, Pixels(24), TRUE);
    top += Pixels(26);
  }
  top += gap;
  MoveWindow(text_, gap, top, panel, height - top - gap, TRUE);
  scene_.Place(panel + 2 * gap, gap, width - panel - 3 * gap, height - 2 * gap);
}

void MainWindow::OnCommand(int control_id, int notification) {
  if (control_id == IDOK) {
    ShowQuery();
  } else if (control_id == kListId && notification == LBN_SELCHANGE) {
    const LRESULT index = SendMessageW(list_, LB_GETCURSEL, 0, 0);
    if (index >= 0) {
      ShowMolecule(tables_->molecules[static_cast<std::size_t>(index)]);
    }
  }
}

// Найти то, что введено. Нет в таблице — молекула на экране остаётся
// прежней.
void MainWindow::ShowQuery() {
  wchar_t buffer[256] = {};
  GetWindowTextW(input_, buffer, 256);
  const std::string query = ToUtf8(buffer);
  const chem::MoleculeEntry* molecule = chem::FindMolecule(*tables_, query);
  if (molecule == nullptr) {
    const std::string message = "«" + query +
                                "» нет в таблице молекул.\r\n\r\n"
                                "Введите название или формулу из списка выше.";
    SetWindowTextW(text_, ToWide(message).c_str());
    return;
  }
  Select(*molecule);
}

void MainWindow::ShowMolecule(const chem::MoleculeEntry& molecule) {
  chem::Analysis analysis;
  std::string error;
  if (!chem::Analyze(*tables_, molecule, analysis, error)) {
    const std::string message = "Разобрать молекулу не удалось: " + error;
    SetWindowTextW(text_, ToWide(message).c_str());
    return;
  }
  SetWindowTextW(text_, ToWide(Describe(*tables_, analysis)).c_str());
  scene_.Show(*tables_, analysis);
}

int MainWindow::Pixels(int size) const {
  return static_cast<int>(size * scale_ + 0.5);
}

}  // namespace molview
