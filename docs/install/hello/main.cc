// Пробная программа 1: если она собралась и напечатала строки ниже,
// компилятор C++ и CMake установлены правильно.

#include <iostream>
#include <string>
#include <vector>

int main() {
  // Несколько молекул — просто чтобы проверить строки и векторы.
  const std::vector<std::string> molecules = {"CH4", "H2O", "NH3", "BF3",
                                              "CO2"};
  std::cout << "Компилятор работает. Молекул в списке: " << molecules.size()
            << "\n";
  for (const std::string& formula : molecules) {
    std::cout << "  " << formula << "\n";
  }
  return 0;
}
