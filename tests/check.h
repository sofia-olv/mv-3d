// Мелочи, общие для проверок: вывод «ок / НЕТ», счётчик неудач и таблицы.

#ifndef TESTS_CHECK_H_
#define TESTS_CHECK_H_

#include <cmath>
#include <cstdio>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

namespace tests {

// Консоль Windows по умолчанию не в UTF-8, и русский текст превращается в
// кашу.
inline void EnableUtf8Console() {
#ifdef _WIN32
  SetConsoleOutputCP(CP_UTF8);
#endif
}

// Дополнить строку пробелами до width символов. Русская буква в UTF-8 —
// два байта, но один символ, поэтому считаются только первые байты букв.
inline std::string Pad(const std::string& text, std::size_t width) {
  std::size_t letters = 0;
  for (char byte : text) {
    if ((static_cast<unsigned char>(byte) & 0xC0) != 0x80) ++letters;
  }
  return letters >= width ? text : text + std::string(width - letters, ' ');
}

// Число с digits цифрами после запятой: Fixed(104.47) → «104,5»,
// Fixed(1.07, 2) → «1,07».
inline std::string Fixed(double value, int digits = 1) {
  // чтобы не печаталось «-0,0»
  if (std::fabs(value) < 0.5 * std::pow(10.0, -digits)) value = 0;
  char buffer[32];
  std::snprintf(buffer, sizeof(buffer), "%.*f", digits, value);
  std::string text = buffer;
  const std::size_t point = text.find('.');
  if (point != std::string::npos) text[point] = ',';
  return text;
}

// Счётчик проверок: печатает каждую и помнит, сколько не прошло.
class Checker {
 public:
  Checker() = default;
  Checker(const Checker&) = delete;
  Checker& operator=(const Checker&) = delete;

  void Check(bool ok, const std::string& what) {
    std::printf("  %s  %s\n", ok ? "ок " : "НЕТ", what.c_str());
    if (!ok) ++failed_;
  }

  // Код завершения программы: 0 — всё прошло.
  int Finish() const {
    if (failed_ == 0) {
      std::printf("\nВСЕ ПРОВЕРКИ ПРОЙДЕНЫ.\n");
      return 0;
    }
    std::printf("\nНе пройдено проверок: %d.\n", failed_);
    return 1;
  }

 private:
  int failed_ = 0;
};

}  // namespace tests

#endif  // TESTS_CHECK_H_
