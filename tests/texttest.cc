// Проверка строк (шаг 1): что делают подпрограммы из core/text.h.
// Запуск: build/texttest.exe.
//
// Для каждого примера печатается, что подали на вход и что получилось, —
// эту таблицу можно взять в отчёт.

#include <cstdio>
#include <string>
#include <vector>

#include "core/text.h"
#include "tests/check.h"

namespace {

using tests::Checker;

// Строка в кавычках — чтобы были видны пробелы по краям.
std::string Quoted(const std::string& text) { return "«" + text + "»"; }

// Куски строки через запятую, каждый в кавычках: «a», «b».
std::string Joined(const std::vector<std::string>& parts) {
  std::string joined;
  for (const std::string& part : parts) {
    if (!joined.empty()) joined += ", ";
    joined += Quoted(part);
  }
  return joined;
}

// Одна строка таблицы: вызов, его результат и совпал ли он с ожидаемым.
void Expect(const std::string& call, const std::string& result,
            const std::string& expected, Checker& checker) {
  checker.Check(result == expected, tests::Pad(call, 34) + "→ " + result);
}

void CheckTrimAndSplit(Checker& checker) {
  std::printf("\nTrim — убрать пробелы по краям\n");
  Expect("Trim(«  вода  »)", Quoted(chem::Trim("  вода  ")), "«вода»", checker);
  Expect("Trim(«   »)", Quoted(chem::Trim("   ")), "«»", checker);

  std::printf("\nSplit — разрезать строку таблицы по «|»\n");
  Expect("Split(«Вода | H2O | O», '|')",
         Joined(chem::Split("Вода | H2O | O", '|')), "«Вода», «H2O», «O»",
         checker);
  Expect("Split(«a||b», '|')", Joined(chem::Split("a||b", '|')), "«a», «», «b»",
         checker);

  std::printf("\nSplitWords — разрезать по пробелам\n");
  Expect("SplitWords(«  =O   =O »)", Joined(chem::SplitWords("  =O   =O ")),
         "«=O», «=O»", checker);
}

void CheckToLower(Checker& checker) {
  std::printf("\nToLower — строчные буквы\n");
  Expect("ToLower(«H2O»)", chem::ToLower("H2O"), "h2o", checker);
  Expect("ToLower(«ВОДА»)", chem::ToLower("ВОДА"), "вода", checker);
  Expect("ToLower(«Трифторид Бора»)", chem::ToLower("Трифторид Бора"),
         "трифторид бора", checker);
  Expect("ToLower(«СЕРОВОДОРОД»)", chem::ToLower("СЕРОВОДОРОД"), "сероводород",
         checker);
  Expect("ToLower(«Ёлка»)", chem::ToLower("Ёлка"), "елка", checker);
}

void CheckFormulas(Checker& checker) {
  std::printf("\nSubscript и PrettyFormula — формула с индексами\n");
  Expect("Subscript(12)", chem::Subscript(12), "₁₂", checker);
  Expect("PrettyFormula(«H2O»)", chem::PrettyFormula("H2O"), "H₂O", checker);
  Expect("PrettyFormula(«CH2Cl2»)", chem::PrettyFormula("CH2Cl2"), "CH₂Cl₂",
         checker);
  Expect("PrettyFormula(«NH4+»)", chem::PrettyFormula("NH4+"), "NH₄⁺", checker);
}

}  // namespace

int main() {
  tests::EnableUtf8Console();
  std::printf("Проверка строк (core/text.h)\n");
  Checker checker;
  CheckTrimAndSplit(checker);
  CheckToLower(checker);
  CheckFormulas(checker);
  return checker.Finish();
}
