// Структуры, которыми ядро и программа обмениваются через API (chem/api.h).
// Здесь только данные — никакой графики и никакого Windows.

#ifndef INCLUDE_CHEM_TYPES_H_
#define INCLUDE_CHEM_TYPES_H_

#include <string>
#include <vector>

#include "chem/vec.h"

namespace chem {

// ── то, что лежит в таблицах data/ ─────────────────────────────────────

// Строка таблицы элементов (data/elements.txt).
struct ElementInfo {
  std::string symbol;
  int atomic_number = 0;  // порядковый номер в таблице Менделеева
  std::string name;
  int valence = 0;                 // число валентных электронов
  double electronegativity = 0.0;  // по Полингу
  double radius = 0.0;             // ковалентный радиус одинарной связи, Å
};

// Лиганд — атом, связанный с центральным.
struct Ligand {
  std::string element;
  int order = 1;  // кратность связи с центральным атомом: 1, 2 или 3
};

// Строка таблицы молекул (data/molecules.txt).
struct MoleculeEntry {
  std::string name;
  std::string formula;  // так, как её вводят: «H2O», «NH4+»
  std::string center;   // символ центрального атома
  std::vector<Ligand> ligands;
  int charge = 0;  // заряд частицы: 0 у молекулы, +1 у NH₄⁺
  // Измеренный угол: какой («H-O-H») и сколько градусов.
  bool has_experiment = false;
  std::string experiment_label;
  double experiment_angle = 0.0;
};

// Обе таблицы вместе. Их читает LoadTables, а дальше программа хранит этот
// объект у себя и передаёт в функции ядра — глобальных переменных нет.
// Указатели на строки таблиц (const MoleculeEntry*) действительны, пока
// объект жив и не меняется.
struct Tables {
  std::vector<ElementInfo> elements;
  std::vector<MoleculeEntry> molecules;
};

// ── то, что ядро считает ───────────────────────────────────────────────

// Атом в пространстве. Координаты в ангстремах, центральный атом — в начале.
struct Atom {
  std::string element;
  Vec3 position;
};

// Связь между атомами с номерами first_atom и second_atom.
struct Bond {
  int first_atom = 0;
  int second_atom = 0;
  int order = 1;
};

// Валентный угол между двумя лигандами при центральном атоме (у него
// номер 0).
struct BondAngle {
  int first_ligand = 0;
  int second_ligand = 0;
  std::string label;     // подпись вида «H-O-H»
  double degrees = 0.0;  // угол в построенной модели
};

// Всё, что ядро узнало о молекуле.
struct Analysis {
  const MoleculeEntry* entry =
      nullptr;                 // строка таблицы, по которой шёл разбор
  std::string formula_pretty;  // с подстрочными цифрами: «H₂O», «NH₄⁺»

  // Атомы: номер 0 — центральный, дальше лиганды в порядке таблицы.
  std::vector<Atom> atoms;
  std::vector<Bond> bonds;

  // Электронное строение центрального атома — по шагам, как на доске.
  int valence = 0;         // валентные электроны центрального атома
  int bond_order_sum = 0;  // сумма кратностей: столько электронов ушло на связи
  int sigma = 0;           // число σ-связей = число лигандов
  int lone_pairs = 0;      // (валентные − заряд − сумма кратностей) / 2
  int steric = 0;          // стерическое число = σ-связи + неподелённые пары
  std::string hybrid;      // гибридизация: «sp», «sp²», «sp³»
  std::string axe;         // тип по Гиллеспи: «AX₂E₂»
  std::string electron_geometry;  // как расположены электронные группы
  std::string shape;              // форма молекулы по положению ядер

  double ideal_angle = 0.0;  // угол между гибридными орбиталями
  double predicted_angle =
      0.0;  // с поправкой на пары: по нему построена модель
  std::vector<BondAngle> angles;

  // Направления всех гибридных орбиталей центра (единичные векторы).
  // Первые bonding_orbitals из них смотрят на лиганды, остальные — на
  // неподелённые пары.
  std::vector<Vec3> orbital_dirs;
  int bonding_orbitals = 0;
  std::vector<Vec3> lone_pair_dirs;  // направления неподелённых пар

  bool polar = false;
  std::string polar_reason;  // почему полярна или нет — одной фразой
};

}  // namespace chem

#endif  // INCLUDE_CHEM_TYPES_H_
