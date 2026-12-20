// Чтение таблиц data/elements.txt и data/molecules.txt и поиск элемента.
//
// Формат таблиц простой: одна строка — одна запись, поля через «|»,
// строки с «#» — комментарии. Разбирается он стандартными средствами:
// getline читает строку, Split режет её на поля.
//
// Ошибка в таблице не должна превращаться в непонятное поведение программы,
// поэтому каждое поле проверяется — число ли это и в разумных ли пределах,
// — а сообщение об ошибке называет файл, строку и что именно не так.

#include <charconv>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <vector>

#include "chem/api.h"
#include "core/text.h"

namespace chem {

namespace {

constexpr std::size_t kTableFields = 6;  // полей в строке обеих таблиц
constexpr std::size_t kMaxElements = 118;
constexpr std::size_t kMaxMolecules = 1000;

// Строка таблицы: откуда она (для сообщений об ошибках) и её поля.
struct Row {
  std::string file;
  int line = 0;
  std::vector<std::string> fields;
};

// Сообщение об ошибке в строке таблицы: файл, номер строки, что не так.
std::string RowError(const Row& row, const std::string& message) {
  return row.file + ", строка " + std::to_string(row.line) + ": " + message;
}

// Число для сообщения: 0.7, 2.5, 118 — без лишних нулей.
std::string ShortNumber(double value) {
  char buffer[32];
  std::snprintf(buffer, sizeof(buffer), "%g", value);
  return buffer;
}

// Число из текста целиком: «12» — да, «12abc» и пустая строка — нет.
// Знак «+» перед числом разрешён: так пишут заряд. Работает и для целых,
// и для дробных чисел — тип числа задаёт value.
template <typename Number>
bool ParseNumber(const std::string& text, Number& value) {
  const bool plus = text.size() > 1 && text[0] == '+' && text[1] != '-';
  const char* begin = text.data() + (plus ? 1 : 0);
  const char* end = text.data() + text.size();
  const std::from_chars_result result = std::from_chars(begin, end, value);
  return begin != end && result.ec == std::errc() && result.ptr == end;
}

// Разбор полей одной строки таблицы. Каждое число проверяется: число ли это
// и в разумных ли пределах. Запоминается первая ошибка, следующие проверки
// после неё уже ничего не меняют.
class FieldReader {
 public:
  explicit FieldReader(const Row& row) : row_(row) {}
  FieldReader(const FieldReader&) = delete;
  FieldReader& operator=(const FieldReader&) = delete;

  // Целое число; low…high — допустимые значения.
  int Integer(const std::string& text, const std::string& what, int low,
              int high);
  // Дробное число через точку; low…high — допустимые значения.
  double Real(const std::string& text, const std::string& what, double low,
              double high);
  // Запомнить ошибку, если раньше её не было.
  void Fail(const std::string& message);

  bool ok() const { return error_.empty(); }
  const std::string& error() const { return error_; }

 private:
  const Row& row_;
  std::string error_;
};

int FieldReader::Integer(const std::string& text, const std::string& what,
                         int low, int high) {
  int value = 0;
  if (!ParseNumber(text, value)) {
    Fail(what + " — не целое число: «" + text + "»");
  } else if (value < low || value > high) {
    Fail(what + " " + text + " — должно быть от " + std::to_string(low) +
         " до " + std::to_string(high));
  }
  return value;
}

double FieldReader::Real(const std::string& text, const std::string& what,
                         double low, double high) {
  double value = 0.0;
  if (!ParseNumber(text, value)) {
    Fail(what + " — не число: «" + text +
         "» (дробная часть пишется через точку)");
  } else if (value < low || value > high) {
    Fail(what + " " + text + " — должно быть от " + ShortNumber(low) + " до " +
         ShortNumber(high));
  }
  return value;
}

void FieldReader::Fail(const std::string& message) {
  if (error_.empty()) error_ = RowError(row_, message);
}

// Где лежит каталог data: в folder или уровнем выше.
bool FindDataFolder(const std::string& folder, std::filesystem::path& data,
                    std::string& error) {
  const std::filesystem::path base = std::filesystem::u8path(folder);
  for (const std::filesystem::path& candidate :
       {base / "data", base / ".." / "data"}) {
    std::error_code code;
    if (std::filesystem::exists(candidate / "molecules.txt", code)) {
      data = candidate;
      return true;
    }
  }
  error = "Не найден каталог data с таблицами (искали в «" + folder +
          "» и уровнем выше)";
  return false;
}

// Все строки файла, кроме пустых и комментариев, уже разрезанные на поля.
bool ReadRows(const std::filesystem::path& path, std::vector<Row>& rows,
              std::string& error) {
  std::ifstream in(path);
  if (!in) {
    error = "Не удалось открыть " + path.u8string();
    return false;
  }
  std::string text;
  for (int line = 1; std::getline(in, text); ++line) {
    // Блокнот иногда ставит в начало файла метку UTF-8 — она не нужна
    if (line == 1 && text.rfind("\xEF\xBB\xBF", 0) == 0) text.erase(0, 3);
    const std::string clean = Trim(text);
    if (clean.empty() || clean[0] == '#') continue;
    rows.push_back(Row{path.filename().u8string(), line, Split(clean, '|')});
    if (rows.back().fields.size() != kTableFields) {
      error =
          RowError(rows.back(),
                   "ожидалось полей: " + std::to_string(kTableFields) +
                       ", а их " + std::to_string(rows.back().fields.size()));
      return false;
    }
  }
  return true;
}

// Символ элемента: одна-две латинские буквы, первая заглавная («C», «Cl»).
bool IsElementSymbol(const std::string& symbol) {
  if (symbol.empty() || symbol.size() > 2) return false;
  if (symbol[0] < 'A' || symbol[0] > 'Z') return false;
  return symbol.size() == 1 || (symbol[1] >= 'a' && symbol[1] <= 'z');
}

bool ParseElement(const Row& row, ElementInfo& element, std::string& error) {
  FieldReader reader(row);
  element.symbol = row.fields[0];
  if (!IsElementSymbol(element.symbol)) {
    reader.Fail(
        "символ элемента — одна-две латинские буквы, первая "
        "заглавная: «" +
        element.symbol + "»");
  }
  element.atomic_number =
      reader.Integer(row.fields[1], "порядковый номер", 1, 118);
  element.name = row.fields[2];
  element.valence =
      reader.Integer(row.fields[3], "число валентных электронов", 1, 8);
  element.electronegativity =
      reader.Real(row.fields[4], "электроотрицательность", 0.7, 4.0);
  element.radius = reader.Real(row.fields[5], "радиус", 0.25, 2.5);
  error = reader.error();
  return reader.ok();
}

// «=O» → кислород двойной связью, «#N» → азот тройной, «H» → водород
// одинарной.
Ligand ParseLigand(const std::string& text) {
  Ligand ligand;
  ligand.element = text;
  if (text[0] == '=' || text[0] == '#') {
    ligand.order = text[0] == '=' ? 2 : 3;
    ligand.element = text.substr(1);
  }
  return ligand;
}

// Опыт: «H-O-H 104.5» или прочерк.
void ParseExperiment(const Row& row, FieldReader& reader,
                     MoleculeEntry& molecule) {
  const std::vector<std::string> parts = SplitWords(row.fields[5]);
  if (parts.size() == 1 && parts[0] == "-") return;
  if (parts.size() != 2) {
    reader.Fail("опыт пишется как «H-O-H 104.5» или прочерком");
    return;
  }
  molecule.has_experiment = true;
  molecule.experiment_label = parts[0];
  molecule.experiment_angle = reader.Real(parts[1], "опытный угол", 0, 180);
}

bool ParseMolecule(const Row& row, MoleculeEntry& molecule,
                   std::string& error) {
  FieldReader reader(row);
  molecule.name = row.fields[0];
  molecule.formula = row.fields[1];
  molecule.center = row.fields[2];
  if (molecule.name.empty() || molecule.formula.empty()) {
    reader.Fail("нет названия или формулы");
  }
  for (const std::string& word : SplitWords(row.fields[3])) {
    molecule.ligands.push_back(ParseLigand(word));
  }
  if (molecule.ligands.size() < 2 || molecule.ligands.size() > 4) {
    reader.Fail("лигандов должно быть от 2 до 4, а их " +
                std::to_string(molecule.ligands.size()));
  }
  molecule.charge = reader.Integer(row.fields[4], "заряд", -1, 1);
  ParseExperiment(row, reader, molecule);
  error = reader.error();
  return reader.ok();
}

// Прочитать таблицу целиком: каждую строку разбирает parse — ParseElement
// или ParseMolecule. Строк в таблице должно быть не больше max_rows.
template <typename Entry>
bool ReadTable(const std::filesystem::path& path, std::size_t max_rows,
               bool (*parse)(const Row&, Entry&, std::string&),
               std::vector<Entry>& entries, std::string& error) {
  std::vector<Row> rows;
  if (!ReadRows(path, rows, error)) return false;
  if (rows.size() > max_rows) {
    error = path.filename().u8string() + ": записей больше, чем " +
            std::to_string(max_rows);
    return false;
  }
  for (const Row& row : rows) {
    Entry entry;
    if (!parse(row, entry, error)) return false;
    entries.push_back(entry);
  }
  return true;
}

}  // namespace

bool LoadTables(const std::string& folder, Tables& tables, std::string& error) {
  tables = Tables();
  std::filesystem::path data;
  return FindDataFolder(folder, data, error) &&
         ReadTable(data / "elements.txt", kMaxElements, ParseElement,
                   tables.elements, error) &&
         ReadTable(data / "molecules.txt", kMaxMolecules, ParseMolecule,
                   tables.molecules, error);
}

const ElementInfo* FindElement(const Tables& tables,
                               const std::string& symbol) {
  for (const ElementInfo& element : tables.elements) {
    if (element.symbol == symbol) return &element;
  }
  return nullptr;
}

}  // namespace chem
