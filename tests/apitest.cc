// Проверка API: то, что программа вправе ждать от ЛЮБОЙ реализации ядра.
// Запуск: build/apitest.exe из корня проекта.
//
// Знает только chem/api.h, поэтому одна и та же проверка собирается и с
// настоящим ядром, и с заглушкой — и обе обязаны её проходить. Молекулы
// взяты те, что есть в заглушке: по одной на каждую гибридизацию.

#include <cmath>
#include <cstdio>
#include <string>

#include "chem/api.h"
#include "tests/check.h"

namespace {

using chem::Analysis;
using chem::MoleculeEntry;
using chem::Tables;
using tests::Checker;

// Числа равны с точностью tolerance.
bool AlmostEqual(double first, double second, double tolerance) {
  return std::fabs(first - second) <= tolerance;
}

void CheckSearch(const Tables& tables, Checker& checker) {
  std::printf("\nПоиск\n");
  const MoleculeEntry* water = chem::FindMolecule(tables, "Вода");
  checker.Check(water != nullptr && water->formula == "H2O",
                "«Вода» находится по названию");
  checker.Check(chem::FindMolecule(tables, "вода") == water,
                "и строчными буквами");
  checker.Check(chem::FindMolecule(tables, "H2O") == water, "и по формуле");
  checker.Check(chem::FindMolecule(tables, "  H2O ") == water,
                "пробелы по краям не мешают");
  checker.Check(chem::FindMolecule(tables, "кофеин") == nullptr,
                "неизвестная молекула — nullptr");
  checker.Check(chem::FindMolecule(tables, "") == nullptr,
                "пустой запрос — nullptr");
  const chem::ElementInfo* oxygen = chem::FindElement(tables, "O");
  checker.Check(
      oxygen != nullptr && oxygen->atomic_number == 8 && oxygen->valence == 6,
      "кислород: Z = 8, 6 валентных электронов");
  checker.Check(chem::FindElement(tables, "Zz") == nullptr,
                "неизвестный элемент — nullptr");
}

// Номера атомов и связей сходятся, центр в начале координат.
bool AtomsConsistent(const Analysis& analysis) {
  const std::size_t ligands = analysis.entry->ligands.size();
  bool ok =
      analysis.atoms.size() == ligands + 1 && analysis.bonds.size() == ligands;
  ok = ok && chem::Length(analysis.atoms[0].position) < 1e-9 &&
       analysis.atoms[0].element == analysis.entry->center;
  for (const chem::Bond& bond : analysis.bonds) {
    ok = ok && bond.first_atom == 0 && bond.second_atom >= 1 &&
         bond.second_atom < static_cast<int>(analysis.atoms.size());
  }
  return ok;
}

// Требования к любому разбору.
void CheckShape(const Analysis& analysis, const std::string& name,
                Checker& checker) {
  checker.Check(AtomsConsistent(analysis),
                name +
                    ": центр — атом 0 в начале координат, связи идут "
                    "от него к лигандам");
  checker.Check(analysis.orbital_dirs.size() ==
                        static_cast<std::size_t>(analysis.steric) &&
                    analysis.lone_pair_dirs.size() ==
                        static_cast<std::size_t>(analysis.lone_pairs) &&
                    analysis.bonding_orbitals == analysis.sigma,
                name + ": орбиталей столько, каково стерическое число");
  bool angles_ok = !analysis.angles.empty();
  for (const chem::BondAngle& angle : analysis.angles) {
    angles_ok =
        angles_ok && AlmostEqual(angle.degrees, analysis.predicted_angle, 0.1);
  }
  checker.Check(angles_ok, name + ": углы модели равны предсказанному");
}

// Что должно получиться для одной молекулы.
struct Expected {
  const char* formula;
  int lone_pairs;
  const char* hybrid;
  double angle;
  bool polar;
};

void CheckMolecule(const Tables& tables, const Expected& expected,
                   Checker& checker) {
  const std::string formula = expected.formula;
  const MoleculeEntry* molecule = chem::FindMolecule(tables, formula);
  Analysis analysis;
  std::string error;
  if (molecule == nullptr ||
      !chem::Analyze(tables, *molecule, analysis, error)) {
    checker.Check(false, formula + " есть в таблице и разбирается " + error);
    return;
  }
  std::printf("\n%s (%s)\n", molecule->name.c_str(),
              analysis.formula_pretty.c_str());
  checker.Check(analysis.entry == molecule,
                formula + ": entry указывает на строку таблицы");
  checker.Check(analysis.lone_pairs == expected.lone_pairs &&
                    analysis.steric == analysis.sigma + analysis.lone_pairs &&
                    analysis.hybrid == expected.hybrid,
                formula + ": пар " + std::to_string(expected.lone_pairs) +
                    ", " + expected.hybrid);
  checker.Check(AlmostEqual(analysis.predicted_angle, expected.angle, 0.1),
                formula + ": угол " + tests::Fixed(expected.angle));
  checker.Check(
      analysis.polar == expected.polar && !analysis.polar_reason.empty(),
      formula + (expected.polar ? ": полярна" : ": неполярна"));
  CheckShape(analysis, formula, checker);
}

}  // namespace

int main() {
  tests::EnableUtf8Console();
  std::printf("Проверка API ядра (chem/api.h)\n");
  Checker checker;
  Tables tables;
  std::string error;
  if (!chem::LoadTables(".", tables, error)) {
    checker.Check(false, "таблицы читаются: " + error);
    return checker.Finish();
  }
  CheckSearch(tables, checker);
  CheckMolecule(tables, {"H2O", 2, "sp³", 104.47, true}, checker);
  CheckMolecule(tables, {"BF3", 0, "sp²", 120.0, false}, checker);
  CheckMolecule(tables, {"CO2", 0, "sp", 180.0, false}, checker);
  return checker.Finish();
}
