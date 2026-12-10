// Работа со строками: всё, что нужно для чтения таблиц и поиска.
// Строки везде в UTF-8 — русская буква занимает в них два байта.

#ifndef CORE_TEXT_H_
#define CORE_TEXT_H_

#include <string>
#include <vector>

namespace chem {

// Строка без пробелов и табуляций по краям.
std::string Trim(const std::string& text);

// Разрезать строку по символу-разделителю; каждый кусок обрезается Trim.
std::vector<std::string> Split(const std::string& text, char separator);

// Разрезать строку по пробелам; пустые куски выбрасываются.
std::vector<std::string> SplitWords(const std::string& text);

// Нижний регистр для латиницы и кириллицы. Ё превращается в е.
std::string ToLower(const std::string& text);

// Число подстрочными цифрами: 2 → «₂».
std::string Subscript(int number);

// Формула с подстрочными цифрами и надстрочным зарядом: «NH4+» → «NH₄⁺».
std::string PrettyFormula(const std::string& formula);

}  // namespace chem

#endif  // CORE_TEXT_H_
