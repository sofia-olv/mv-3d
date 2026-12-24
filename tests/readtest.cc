// Проверка чтения таблиц (шаг 3).
// Запуск: build/readtest.exe из корня проекта.
//
// Сначала читает настоящие таблицы из data/. Потом
// записывает во временный каталог таблицы с ошибками — по одной на каждую
// проверку при чтении — и смотрит, что каждая ошибка найдена и названа с
// файлом и номером строки.

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

#include "chem/api.h"
#include "tests/check.h"

namespace {

using tests::Checker;

// Исправные таблицы: два элемента и одна молекула. К ним добавляется
// строка с ошибкой — в элементах она третья, в молекулах вторая.
std::string GoodElements() {
  return "H | 1 | водород  | 1 | 2.20 | 0.31\n"
         "O | 8 | кислород | 6 | 3.44 | 0.66\n";
}

std::string GoodMolecules() {
  return "Вода | H2O | O | H H | 0 | H-O-H 104.5\n";
}

// Таблица с ошибкой: в какой файл добавить строку и что должно оказаться в
// сообщении об ошибке.
struct BrokenTable {
  const char* file;
  const char* line;
  const char* expected;
};

const BrokenTable kBroken[] = {
    {"elements.txt", "C | шесть | углерод | 4 | 2.55 | 0.76",
     "строка 3: порядковый номер — не целое число"},
    {"elements.txt", "C | 6 | углерод | 9 | 2.55 | 0.76",
     "строка 3: число валентных электронов 9 — должно быть от 1 до 8"},
    {"elements.txt", "C | 6 | углерод | 4 | 2,55 | 0.76",
     "дробная часть пишется через точку"},
    {"elements.txt", "c | 6 | углерод | 4 | 2.55 | 0.76",
     "строка 3: символ элемента"},
    {"elements.txt", "C | 6 | углерод | 4 | 2.55",
     "строка 3: ожидалось полей: 6, а их 5"},
    {"molecules.txt", "Ион | OH | O | H | -1 | -",
     "строка 2: лигандов должно быть от 2 до 4, а их 1"},
    {"molecules.txt", "Вода2 | H2O2 | O | H H | +x | -",
     "строка 2: заряд — не целое число"},
    {"molecules.txt", "Вода2 | H2O2 | O | H H | 0 | H-O-H 190",
     "строка 2: опытный угол 190 — должно быть от 0 до 180"},
};

void CheckRealTables(const chem::Tables& tables, Checker& checker) {
  std::printf("Таблицы из data/: элементов %zu, молекул %zu\n\n",
              tables.elements.size(), tables.molecules.size());
  checker.Check(tables.elements.size() >= 12, "элементов не меньше 12");
  checker.Check(tables.molecules.size() >= 22, "молекул не меньше 22");
  const chem::ElementInfo* chlorine = chem::FindElement(tables, "Cl");
  checker.Check(chlorine != nullptr && chlorine->radius == 1.02,
                "хлор: ковалентный радиус 1.02 Å");
}

void WriteFile(const std::filesystem::path& path, const std::string& text) {
  std::ofstream out(path, std::ios::binary);
  out << text;
}

// Записать во временный каталог таблицы с ошибкой broken и прочитать их.
// Возвращает текст ошибки или пустую строку, если ошибки не нашлось.
std::string ReadBroken(const BrokenTable& broken) {
  std::error_code code;
  const std::filesystem::path root =
      std::filesystem::temp_directory_path(code) / "molview-readtest";
  std::filesystem::create_directories(root / "data", code);
  const std::string extra = std::string(broken.line) + "\n";
  const bool elements = std::string(broken.file) == "elements.txt";
  WriteFile(root / "data" / "elements.txt",
            GoodElements() + (elements ? extra : ""));
  WriteFile(root / "data" / "molecules.txt",
            GoodMolecules() + (elements ? "" : extra));
  chem::Tables tables;
  std::string error;
  chem::LoadTables(root.u8string(), tables, error);
  return error;
}

void CheckBrokenTables(Checker& checker) {
  std::printf("\nОшибки в таблицах\n");
  const BrokenTable good = {"molecules.txt", "", ""};
  checker.Check(ReadBroken(good).empty(), "исправные таблицы читаются");
  for (const BrokenTable& broken : kBroken) {
    const std::string error = ReadBroken(broken);
    checker.Check(error.find(broken.expected) != std::string::npos &&
                      error.find(broken.file) != std::string::npos,
                  std::string(broken.line) + "\n         → " + error);
  }
}

}  // namespace

int main() {
  tests::EnableUtf8Console();
  Checker checker;
  chem::Tables tables;
  std::string error;
  if (!chem::LoadTables(".", tables, error)) {
    checker.Check(false, "таблицы из data/ читаются: " + error);
    return checker.Finish();
  }
  CheckRealTables(tables, checker);
  CheckBrokenTables(checker);
  return checker.Finish();
}
