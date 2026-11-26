// ЗАГЛУШКА ЯДРА — вторая реализация chem/api.h.
//
// Зачем она. Программа и ядро пишутся одновременно, и программе с первого
// дня нужно что-то показывать. Заглушка знает три молекулы — по одной на
// каждую гибридизацию: вода (sp³), трифторид бора (sp²), углекислый газ
// (sp). Ответы на их разбор записаны прямо здесь: числа посчитаны заранее,
// на бумаге. Файлов заглушка не читает и ничего не считает.
//
// Обещания API (tests/apitest.cc) она выполняет так же, как настоящее ядро.

#include <string>
#include <vector>

#include "chem/api.h"

namespace chem {

namespace {

constexpr double kTetrahedral = 109.4712206;  // угол тетраэдра, градусы

// Почему молекула неполярна, если все её связи одинаковые.
std::string SymmetricReason() {
  return "одинаковые связи расположены симметрично, и их диполи гасят друг "
         "друга";
}

ElementInfo MakeElement(const char* symbol, int atomic_number, const char* name,
                        int valence, double electronegativity, double radius) {
  ElementInfo element;
  element.symbol = symbol;
  element.atomic_number = atomic_number;
  element.name = name;
  element.valence = valence;
  element.electronegativity = electronegativity;
  element.radius = radius;
  return element;
}

MoleculeEntry MakeMolecule(const char* name, const char* formula,
                           const char* center, std::vector<Ligand> ligands,
                           const char* label, double angle) {
  MoleculeEntry molecule;
  molecule.name = name;
  molecule.formula = formula;
  molecule.center = center;
  molecule.ligands = ligands;
  molecule.has_experiment = true;
  molecule.experiment_label = label;
  molecule.experiment_angle = angle;
  return molecule;
}

// Общая часть ответа: центр в начале координат, лиганды — по готовым
// координатам.
Analysis Skeleton(const MoleculeEntry& molecule, const char* pretty,
                  std::vector<Vec3> positions) {
  Analysis analysis;
  analysis.entry = &molecule;
  analysis.formula_pretty = pretty;
  analysis.atoms.push_back(Atom{molecule.center, Vec3{0, 0, 0}});
  for (std::size_t k = 0; k < positions.size(); ++k) {
    const Ligand& ligand = molecule.ligands[k];
    analysis.atoms.push_back(Atom{ligand.element, positions[k]});
    analysis.bonds.push_back(Bond{0, static_cast<int>(k) + 1, ligand.order});
    analysis.orbital_dirs.push_back(Normalize(positions[k]));
    analysis.bond_order_sum += ligand.order;
  }
  analysis.sigma = static_cast<int>(positions.size());
  analysis.bonding_orbitals = analysis.sigma;
  return analysis;
}

void AddAngle(int first, int second, double degrees, Analysis& analysis) {
  const std::vector<Atom>& atoms = analysis.atoms;
  const std::string label = atoms[first].element + "-" + atoms[0].element +
                            "-" + atoms[second].element;
  analysis.angles.push_back(BondAngle{first, second, label, degrees});
}

// Вода: O, две связи, две пары. H на расстоянии 0,66 + 0,31 = 0,97 Å.
Analysis Water(const MoleculeEntry& molecule) {
  Analysis water =
      Skeleton(molecule, "H₂O",
               {Vec3{-0.76682, -0.59404, 0}, Vec3{0.76682, -0.59404, 0}});
  water.valence = 6;
  water.lone_pairs = 2;
  water.steric = 4;
  water.hybrid = "sp³";
  water.axe = "AX₂E₂";
  water.electron_geometry = "тетраэдр";
  water.shape = "угловая";
  water.ideal_angle = kTetrahedral;
  water.predicted_angle = kTetrahedral - 5;
  water.lone_pair_dirs = {Vec3{0, 0.57735, 0.81650},
                          Vec3{0, 0.57735, -0.81650}};
  water.orbital_dirs.insert(water.orbital_dirs.end(),
                            water.lone_pair_dirs.begin(),
                            water.lone_pair_dirs.end());
  AddAngle(1, 2, kTetrahedral - 5, water);
  water.polar = true;
  water.polar_reason =
      "неподелённые пары центрального атома нарушают симметрию";
  return water;
}

// Трифторид бора: плоский треугольник, F на расстоянии 0,84 + 0,57 = 1,41 Å.
Analysis BoronTrifluoride(const MoleculeEntry& molecule) {
  Analysis boron = Skeleton(
      molecule, "BF₃",
      {Vec3{0, 1.41, 0}, Vec3{-1.22110, -0.705, 0}, Vec3{1.22110, -0.705, 0}});
  boron.valence = 3;
  boron.steric = 3;
  boron.hybrid = "sp²";
  boron.axe = "AX₃";
  boron.electron_geometry = "плоский треугольник";
  boron.shape = "плоская треугольная";
  boron.ideal_angle = 120;
  boron.predicted_angle = 120;
  AddAngle(1, 2, 120, boron);
  AddAngle(1, 3, 120, boron);
  AddAngle(2, 3, 120, boron);
  boron.polar_reason = SymmetricReason();
  return boron;
}

// Углекислый газ: по прямой, двойные связи на 0,19 Å короче:
// 0,76 + 0,66 − 0,19 = 1,23 Å.
Analysis CarbonDioxide(const MoleculeEntry& molecule) {
  Analysis carbon =
      Skeleton(molecule, "CO₂", {Vec3{-1.23, 0, 0}, Vec3{1.23, 0, 0}});
  carbon.valence = 4;
  carbon.steric = 2;
  carbon.hybrid = "sp";
  carbon.axe = "AX₂";
  carbon.electron_geometry = "по прямой";
  carbon.shape = "линейная";
  carbon.ideal_angle = 180;
  carbon.predicted_angle = 180;
  AddAngle(1, 2, 180, carbon);
  carbon.polar_reason = SymmetricReason();
  return carbon;
}

// Заглушка не умеет менять регистр русских букв, поэтому знает оба
// написания названия.
bool Matches(const MoleculeEntry& molecule, const std::string& query) {
  std::string lower = "углекислый газ";
  if (molecule.name == "Вода") lower = "вода";
  if (molecule.name == "Трифторид бора") lower = "трифторид бора";
  return query == molecule.name || query == lower || query == molecule.formula;
}

}  // namespace

bool LoadTables(const std::string& /*folder*/, Tables& tables,
                std::string& /*error*/) {
  tables.elements = {MakeElement("H", 1, "водород", 1, 2.20, 0.31),
                     MakeElement("B", 5, "бор", 3, 2.04, 0.84),
                     MakeElement("C", 6, "углерод", 4, 2.55, 0.76),
                     MakeElement("O", 8, "кислород", 6, 3.44, 0.66),
                     MakeElement("F", 9, "фтор", 7, 3.98, 0.57)};
  tables.molecules = {
      MakeMolecule("Углекислый газ", "CO2", "C", {{"O", 2}, {"O", 2}}, "O-C-O",
                   180),
      MakeMolecule("Трифторид бора", "BF3", "B", {{"F", 1}, {"F", 1}, {"F", 1}},
                   "F-B-F", 120),
      MakeMolecule("Вода", "H2O", "O", {{"H", 1}, {"H", 1}}, "H-O-H", 104.5)};
  return true;
}

const MoleculeEntry* FindMolecule(const Tables& tables,
                                  const std::string& query) {
  const std::size_t first = query.find_first_not_of(' ');
  if (first == std::string::npos) return nullptr;
  const std::size_t last = query.find_last_not_of(' ');
  const std::string clean = query.substr(first, last - first + 1);
  for (const MoleculeEntry& molecule : tables.molecules) {
    if (Matches(molecule, clean)) return &molecule;
  }
  return nullptr;
}

const ElementInfo* FindElement(const Tables& tables,
                               const std::string& symbol) {
  for (const ElementInfo& element : tables.elements) {
    if (element.symbol == symbol) return &element;
  }
  return nullptr;
}

bool Analyze(const Tables& /*tables*/, const MoleculeEntry& molecule,
             Analysis& analysis, std::string& error) {
  if (molecule.formula == "H2O") {
    analysis = Water(molecule);
  } else if (molecule.formula == "BF3") {
    analysis = BoronTrifluoride(molecule);
  } else if (molecule.formula == "CO2") {
    analysis = CarbonDioxide(molecule);
  } else {
    error = "заглушка не знает молекулу «" + molecule.name + "»";
    return false;
  }
  return true;
}

}  // namespace chem
