#include "app/report.h"

#include <cmath>
#include <cstdio>
#include <string>

namespace molview {

namespace {

std::string SignedNumber(int number) {
  return number > 0 ? "+" + std::to_string(number) : std::to_string(number);
}

// Шаги 1–2: электроны, пары, стерическое число.
std::string ElectronsPart(const chem::Tables& tables,
                          const chem::Analysis& analysis) {
  const std::string& symbol = analysis.atoms[0].element;
  const chem::ElementInfo* center = chem::FindElement(tables, symbol);
  const std::string name = center != nullptr ? center->name : "";
  const int charge = analysis.entry->charge;
  const std::string valence = std::to_string(analysis.valence);
  const std::string bonds = std::to_string(analysis.bond_order_sum);
  std::string text = "Центральный атом: " + symbol + " (" + name + ")\r\n";
  text += "Валентных электронов: " + valence + "\r\n";
  text += "На связи ушло: " + bonds + "\r\n";
  if (charge != 0) text += "Заряд частицы: " + SignedNumber(charge) + "\r\n";
  const std::string minus_charge =
      charge != 0 ? " − (" + SignedNumber(charge) + ")" : "";
  text += "Неподелённых пар: (" + valence + minus_charge + " − " + bonds +
          ") / 2 = " + std::to_string(analysis.lone_pairs) + "\r\n";
  text += "Стерическое число: " + std::to_string(analysis.sigma) + " + " +
          std::to_string(analysis.lone_pairs) + " = " +
          std::to_string(analysis.steric) + "  →  " + analysis.hybrid + "\r\n";
  return text;
}

// Шаги 3–4: форма и углы.
std::string ShapePart(const chem::Analysis& analysis) {
  const chem::MoleculeEntry& entry = *analysis.entry;
  std::string text = "Тип по Гиллеспи: " + analysis.axe + "\r\n";
  text += "Электронные пары: " + analysis.electron_geometry + "\r\n";
  text += "Форма молекулы: " + analysis.shape + "\r\n\r\n";
  text +=
      "Угол между гибридами: " + FormatDegrees(analysis.ideal_angle) + "\r\n";
  if (analysis.lone_pairs > 0) {
    text += "С поправкой на пары: " + FormatDegrees(analysis.predicted_angle) +
            "\r\n";
  }
  if (entry.has_experiment) {
    text += "Опыт (" + entry.experiment_label +
            "): " + FormatDegrees(entry.experiment_angle) + "\r\n";
  }
  return text;
}

}  // namespace

std::string FormatDegrees(double degrees) {
  char buffer[32];
  std::snprintf(buffer, sizeof(buffer), "%.1f°", degrees);
  std::string text = buffer;
  const std::size_t point = text.find('.');
  if (point != std::string::npos) text[point] = ',';  // по-русски — запятая
  return text;
}

std::string Describe(const chem::Tables& tables,
                     const chem::Analysis& analysis) {
  std::string text =
      analysis.entry->name + "   " + analysis.formula_pretty + "\r\n\r\n";
  text += ElectronsPart(tables, analysis) + "\r\n";
  text += ShapePart(analysis) + "\r\n";
  text += std::string("Молекула ") +
          (analysis.polar ? "полярна" : "неполярна") + ": " +
          analysis.polar_reason + ".";
  return text;
}

}  // namespace molview
