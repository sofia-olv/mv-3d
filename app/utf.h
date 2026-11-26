// Перевод строк между UTF-8 (так их хранит ядро) и UTF-16 (так их ждёт
// Windows: все функции с окончанием W — SetWindowTextW, CreateWindowExW).

#ifndef APP_UTF_H_
#define APP_UTF_H_

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <string>

namespace molview {

inline std::wstring ToWide(const std::string& text) {
  if (text.empty()) return L"";
  const int size = static_cast<int>(text.size());
  const int length =
      MultiByteToWideChar(CP_UTF8, 0, text.data(), size, nullptr, 0);
  std::wstring wide(static_cast<std::size_t>(length), L'\0');
  MultiByteToWideChar(CP_UTF8, 0, text.data(), size, &wide[0], length);
  return wide;
}

inline std::string ToUtf8(const std::wstring& wide) {
  if (wide.empty()) return "";
  const int size = static_cast<int>(wide.size());
  const int length = WideCharToMultiByte(CP_UTF8, 0, wide.data(), size, nullptr,
                                         0, nullptr, nullptr);
  std::string text(static_cast<std::size_t>(length), '\0');
  WideCharToMultiByte(CP_UTF8, 0, wide.data(), size, &text[0], length, nullptr,
                      nullptr);
  return text;
}

}  // namespace molview

#endif  // APP_UTF_H_
