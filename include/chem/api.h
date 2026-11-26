// ═══════════════════════════════════════════════════════════════════════
//  API ЯДРА «Строения молекул»
// ═══════════════════════════════════════════════════════════════════════
//
// Единственное, что программа знает о ядре. Реализаций две, и программа не
// знает, с какой из них собрана:
//
//   core/   настоящее ядро: читает таблицы из data/ и всё считает;
//   mock/   заглушка: три зашитые молекулы (вода, трифторид бора,
//           углекислый газ) с готовыми ответами. С ней программа
//           работает, пока ядро ещё пишется.
//
// Выбор — при настройке сборки: cmake -DMOLCORE=core или -DMOLCORE=mock.
// Что обязана уметь любая реализация, проверяет tests/apitest.cc.
//
// Ошибки ядро не «бросает»: функция, которая может не получиться,
// возвращает false и записывает в error понятный текст.

#ifndef INCLUDE_CHEM_API_H_
#define INCLUDE_CHEM_API_H_

#include <string>

#include "chem/types.h"

namespace chem {

// Прочитать таблицы элементов и молекул. Каталог data ищется в folder, а
// если его там нет — уровнем выше (программа лежит в build/, а data —
// рядом с build). Если таблиц нет или в них ошибка, возвращает false, а в
// error — какой файл, какая строка и что не так.
bool LoadTables(const std::string& folder, Tables& tables, std::string& error);

// Найти молекулу по названию («вода») или формуле («H2O»). Регистр букв и
// пробелы по краям не важны. Если такой нет — nullptr.
const MoleculeEntry* FindMolecule(const Tables& tables,
                                  const std::string& query);

// Строка таблицы элементов по символу («Cl») или nullptr.
const ElementInfo* FindElement(const Tables& tables, const std::string& symbol);

// Разобрать молекулу: электронное строение центра, форма, координаты,
// полярность. Если молекулу разобрать нельзя, возвращает false, а в error —
// почему.
bool Analyze(const Tables& tables, const MoleculeEntry& molecule,
             Analysis& analysis, std::string& error);

}  // namespace chem

#endif  // INCLUDE_CHEM_API_H_
