// Текст разбора для поля слева от модели: шаги расчёта словами.

#ifndef APP_REPORT_H_
#define APP_REPORT_H_

#include <string>

#include "chem/api.h"

namespace molview {

// Разбор молекулы по шагам, строки разделены «\r\n» (так их ждёт поле
// Windows).
std::string Describe(const chem::Tables& tables,
                     const chem::Analysis& analysis);

// Угол с одной цифрой после запятой: «104,5°».
std::string FormatDegrees(double degrees);

}  // namespace molview

#endif  // APP_REPORT_H_
