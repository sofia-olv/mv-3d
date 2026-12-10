#include "core/text.h"

#include <sstream>
#include <string>
#include <vector>

namespace chem {

std::string Trim(const std::string& text) {
  const std::size_t first = text.find_first_not_of(" \t\r\n");
  if (first == std::string::npos) return "";
  const std::size_t last = text.find_last_not_of(" \t\r\n");
  return text.substr(first, last - first + 1);
}

std::vector<std::string> Split(const std::string& text, char separator) {
  std::vector<std::string> parts;
  std::size_t start = 0;
  while (true) {
    const std::size_t end = text.find(separator, start);
    parts.push_back(Trim(text.substr(start, end - start)));
    if (end == std::string::npos) return parts;
    start = end + 1;
  }
}

std::vector<std::string> SplitWords(const std::string& text) {
  std::vector<std::string> words;
  std::istringstream in(text);
  std::string word;
  while (in >> word) words.push_back(word);
  return words;
}

// Русские буквы в UTF-8 — это два байта. Заглавные А…П записываются как
// D0 90…D0 9F, а строчные а…п — D0 B0…D0 BF, то есть второй байт больше на
// 0x20. Заглавные Р…Я — D0 A0…D0 AF, а строчные р…я «переезжают» на
// D1 80…D1 8F. Ё — D0 81, ё — D1 91; обе заменяем на е (D0 B5).
std::string ToLower(const std::string& text) {
  std::string lower;
  for (std::size_t i = 0; i < text.size(); ++i) {
    const unsigned char byte = static_cast<unsigned char>(text[i]);
    const unsigned char next =
        i + 1 < text.size() ? static_cast<unsigned char>(text[i + 1]) : 0;
    if (byte >= 'A' && byte <= 'Z') {
      lower += static_cast<char>(byte + 32);
    } else if (byte == 0xD0 && next >= 0x90 && next <= 0x9F) {  // А…П
      lower += "\xD0";
      lower += static_cast<char>(next + 0x20);
      ++i;
    } else if (byte == 0xD0 && next >= 0xA0 && next <= 0xAF) {  // Р…Я
      lower += "\xD1";
      lower += static_cast<char>(next - 0x20);
      ++i;
    } else if ((byte == 0xD0 && next == 0x81) ||
               (byte == 0xD1 && next == 0x91)) {  // Ё и ё
      lower += "\xD0\xB5";
      ++i;
    } else {
      lower += static_cast<char>(byte);
    }
  }
  return lower;
}

std::string Subscript(int number) {
  static const char* const kDigits[] = {"₀", "₁", "₂", "₃", "₄",
                                        "₅", "₆", "₇", "₈", "₉"};
  std::string result;
  for (char digit : std::to_string(number)) result += kDigits[digit - '0'];
  return result;
}

std::string PrettyFormula(const std::string& formula) {
  std::string pretty;
  for (char symbol : formula) {
    if (symbol >= '0' && symbol <= '9') {
      pretty += Subscript(symbol - '0');
    } else if (symbol == '+') {
      pretty += "⁺";
    } else if (symbol == '-') {
      pretty += "⁻";
    } else {
      pretty += symbol;
    }
  }
  return pretty;
}

}  // namespace chem
