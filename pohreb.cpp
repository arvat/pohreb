// Pohreb - a Windows 3.11 style inventory manager for Linux / X Window System
//
// Author:  Arvat Vladimir
// Install: sudo apt install g++ libfltk1.3-dev
// Build:   g++ -O2 pohreb.cpp -o pohreb $(fltk-config --cxxflags --ldflags)
// Run:     ./pohreb [path/to/pohreb.txt]
// Default data file: ~/pohreb/pohreb.txt

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_File_Chooser.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Input_Choice.H>
#include <FL/Fl_Menu_Bar.H>
#include <FL/Fl_Tooltip.H>
#include <FL/Fl_RGB_Image.H>
#include <FL/Fl_Return_Button.H>
#include <FL/Fl_Table_Row.H>
#include <FL/Fl_Text_Display.H>
#include <FL/fl_ask.H>
#include <FL/fl_draw.H>
#include <FL/x.H>

#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

using std::string;
using std::vector;
namespace fs = std::filesystem;
typedef long long Number;     // hundredths, for quantities and money
typedef std::runtime_error Error;

// --------------------------------------------------------------- languages
enum { EN, RO, RU };
static int lang = EN;

static const struct { const char *en, *ro, *ru; } TEXTS[] = {
    {"Not a valid number: ", "Număr incorect: ", "Неверное число: "},
    {"Use at most 2 decimal places: ", "Folosiți cel mult 2 zecimale: ", "Не более 2 знаков после запятой: "},
    {"Number is too large: ", "Numărul este prea mare: ", "Слишком большое число: "},
    {"Date must be YYYY-MM-DD: ", "Data trebuie să fie AAAA-LL-ZZ: ", "Дата должна быть ГГГГ-ММ-ДД: "},
    {"The value cannot be negative.",
     "Valoarea nu poate fi negativă.",
     "Значение не может быть отрицательным."},
    {"in", "intrare", "приход"},
    {"out", "ieșire", "расход"},
    {"count", "inventar", "пересчёт"},
    {"Cannot read ", "Nu se poate citi ", "Не удаётся прочитать "},
    {"duplicate item", "articol duplicat", "товар повторяется"},
    {"type must be in, out or count",
     "tipul trebuie să fie in, out sau count",
     "тип должен быть in, out или count"},
    {"unknown record or wrong number of fields",
     "înregistrare necunoscută sau număr greșit de câmpuri",
     "неизвестная запись или неверное число полей"},
    {"\nLine ", "\nLinia ", "\nСтрока "},
    {"Error while reading ", "Eroare la citirea ", "Ошибка при чтении "},
    {"\nUnknown item: ", "\nArticol necunoscut: ", "\nНеизвестный товар: "},
    {"Cannot write in ", "Nu se poate scrie în ", "Не удаётся записать в "},
    {"Cannot save: ", "Nu se poate salva: ", "Не удаётся сохранить: "},
    {"Close", "Închide", "Закрыть"},
    {"Cancel", "Anulează", "Отмена"},
    {"The data file was changed by another program. Nothing was saved.\nUse File > Reload from disk, then try again.",
     "Fișierul de date a fost modificat de alt program. Nu s-a salvat nimic.\nFolosiți Fișier > Reîncarcă de pe disc, apoi încercați din nou.",
     "Файл данных изменён другой программой. Ничего не сохранено.\nВыберите Файл > Перечитать с диска и повторите."},
    {"(none)", "(niciuna)", "(нет)"},
    {"Minimize", "Minimizează", "Свернуть"},
    {"Restore", "Restaurează", "Восстановить"},
    {"Maximize", "Maximizează", "Развернуть"},
    {"(all)", "(toate)", "(все)"},
    {"The stock would go below zero. Save anyway?",
     "Stocul ar deveni negativ. Salvați oricum?",
     "Остаток станет отрицательным. Всё равно сохранить?"},
    {"The date cannot be in the future.", "Data nu poate fi în viitor.", "Дата не может быть в будущем."},
    {"Goods in...", "Intrare...", "Приход..."},
    {"Goods out...", "Ieșire...", "Расход..."},
    {"Goods in: ", "Intrare: ", "Приход: "},
    {"Goods out: ", "Ieșire: ", "Расход: "},
    {"In stock: ", "În stoc: ", "В наличии: "},
    {"Date", "Data", "Дата"},
    {"Quantity", "Cantitate", "Количество"},
    {"From / to", "De la / către", "От кого / кому"},
    {"Note", "Notă", "Примечание"},
    {"Save", "Salvează", "Сохранить"},
    {"Enter a quantity greater than zero.",
     "Introduceți o cantitate mai mare decât zero.",
     "Введите количество больше нуля."},
    {"Items", "Articole", "Товары"},
    {"Find:", "Caută:", "Поиск:"},
    {"Category:", "Categorie:", "Категория:"},
    {"Location:", "Loc:", "Место:"},
    {"Low stock only", "Doar stoc mic", "Только мало"},
    {"Item", "Articol", "Товар"},
    {"Category", "Categorie", "Категория"},
    {"Location", "Loc", "Место"},
    {"Unit", "Unitate", "Ед."},
    {"Minimum", "Minim", "Минимум"},
    {"Price", "Preț", "Цена"},
    {"Value", "Valoare", "Стоимость"},
    {"Code", "Cod", "Код"},
    {"Movements", "Mișcări", "Движение"},
    {"Add", "Adaugă", "Добавить"},
    {"Update", "Modifică", "Изменить"},
    {"Clear", "Golește", "Очистить"},
    {"Delete", "Șterge", "Удалить"},
    {"pcs", "buc", "шт"},
    {"Select an item first.", "Selectați mai întâi un articol.", "Сначала выберите товар."},
    {"Enter an item name.", "Introduceți numele articolului.", "Введите название товара."},
    {"That item already exists.", "Acest articol există deja.", "Такой товар уже есть."},
    {"Delete item ", "Ștergeți articolul ", "Удалить товар "},
    {" and its movements: ", " și mișcările lui: ", " и его движения: "},
    {"Item:", "Articol:", "Товар:"},
    {"Type", "Tip", "Тип"},
    {"In", "Intrare", "Приход"},
    {"Out", "Ieșire", "Расход"},
    {"Stock", "Stoc", "Остаток"},
    {"Add an item first, in the Items window.",
     "Adăugați mai întâi un articol, în fereastra Articole.",
     "Сначала добавьте товар в окне «Товары»."},
    {"Select a movement first.", "Selectați mai întâi o mișcare.", "Сначала выберите движение."},
    {"Delete movement: ", "Ștergeți mișcarea: ", "Удалить движение: "},
    {"Show:", "Tip:", "Тип:"},
    {"Favorites", "Favorite", "Избранное"},
    {"Add to Favorites", "Adaugă la favorite", "Добавить в избранное"},
    {"Manage Favorites", "Gestionează favoritele", "Управление избранным"},
    {"Filename:", "Fișier:", "Имя файла:"},
    {"Preview", "Previzualizare", "Просмотр"},
    {"Show hidden files", "Arată fișierele ascunse", "Скрытые файлы"},
    {"New Directory?", "Dosar nou?", "Новая папка?"},
    {"Create a new directory.", "Creează un dosar nou.", "Создать папку."},
    {"My Computer", "Calculatorul meu", "Мой компьютер"},
    {"All Files (*)", "Toate fișierele (*)", "Все файлы (*)"},
    {"Custom Filter", "Filtru propriu", "Свой фильтр"},
    {"That is your data file. Choose another name.",
     "Acesta este fișierul dvs. de date. Alegeți alt nume.",
     "Это ваш файл данных. Выберите другое имя."},
    {"Replace ", "Înlocuiți fișierul ", "Заменить файл "},
    {"Could not write ", "Nu s-a putut scrie ", "Не удалось записать "},
    {"To buy", "De cumpărat", "Купить"},
    {"Save as text...", "Salvează ca text...", "Сохранить..."},
    {"Save the list", "Salvează lista", "Сохранить список"},
    {"Cost", "Cost", "Сумма"},
    {"Items to buy: ", "De cumpărat: ", "Купить товаров: "},
    {"     Cost: ", "     Cost: ", "     Сумма: "},
    {"TO BUY", "DE CUMPĂRAT", "КУПИТЬ"},
    {"Stock count", "Inventariere", "Пересчёт запасов"},
    {"Click an item, type what you counted, then press Enter:",
     "Alegeți un articol, scrieți cât ați numărat, apoi apăsați Enter:",
     "Выберите товар, введите фактическое количество и нажмите Enter:"},
    {"Expected", "Scriptic", "По учёту"},
    {"Counted", "Numărat", "Факт"},
    {"Difference", "Diferență", "Разница"},
    {"Set", "Scrie", "Записать"},
    {"Finish", "Finalizează", "Завершить"},
    {"Counted so far: ", "Numărate: ", "Пересчитано: "},
    {"     Different: ", "     Diferențe: ", "     Расхождений: "},
    {"Type the counted quantity.", "Scrieți cantitatea numărată.", "Введите фактическое количество."},
    {"Nothing has been counted yet.", "Nu ați numărat încă nimic.", "Пока ничего не пересчитано."},
    {"Save the counted quantities?", "Salvați cantitățile numărate?", "Сохранить результаты пересчёта?"},
    {"(not set)", "(nespecificat)", "(не указано)"},
    {"Stock value", "Valoarea stocului", "Стоимость запасов"},
    {"Save report", "Salvează raportul", "Сохранить отчёт"},
    {"STOCK VALUE", "VALOAREA STOCULUI", "СТОИМОСТЬ ЗАПАСОВ"},
    {"BY CATEGORY", "PE CATEGORII", "ПО КАТЕГОРИЯМ"},
    {"BY LOCATION", "PE LOCURI", "ПО МЕСТАМ"},
    {"Total", "Total", "Итого"},
    {"(others)", "(altele)", "(прочее)"},
    {"Graph", "Grafic", "График"},
    {"Items: ", "Articole: ", "Товаров: "},
    {"     Value: ", "     Valoare: ", "     Стоимость: "},
    {"     To buy: ", "     De cumpărat: ", "     Купить: "},
    {"     File: ", "     Fișier: ", "     Файл: "},
    {"Open a data file, or type a new name",
     "Deschideți un fișier de date sau scrieți un nume nou",
     "Откройте файл данных или введите новое имя"},
    {"The data file no longer exists.", "Fișierul de date nu mai există.", "Файла данных больше нет."},
    {"Save a backup copy", "Salvează o copie de rezervă", "Сохранить резервную копию"},
    {"Inventory manager", "Evidența stocurilor", "Учёт запасов"},
    {"Author: ", "Autor: ", "Автор: "},
    {"Data file: ", "Fișier de date: ", "Файл данных: "},
    {"&File", "&Fișier", "&Файл"},
    {"&New or open...", "&Nou sau deschide...", "&Создать или открыть..."},
    {"&Reload from disk", "&Reîncarcă de pe disc", "&Перечитать с диска"},
    {"&Backup copy...", "&Copie de rezervă...", "&Резервная копия..."},
    {"&Import...", "I&mportă...", "&Импорт..."},
    {"Export i&tems...", "Exportă a&rticolele...", "Экспорт &товаров..."},
    {"Export mo&vements...", "Exportă &mișcările...", "Экспорт &движения..."},
    {"Import a CSV file", "Importă un fișier CSV", "Импорт файла CSV"},
    {"Export items", "Exportă articolele", "Экспорт товаров"},
    {"Export movements", "Exportă mișcările", "Экспорт движения"},
    {"Name", "Nume", "Название"},
    {"Line ", "Linia ", "Строка "},
    {": a quote is not closed", ": ghilimelele nu sunt închise", ": кавычки не закрыты"},
    {"unknown item: ", "articol necunoscut: ", "неизвестный товар: "},
    {"This column appears twice: ", "Această coloană apare de două ori: ", "Этот столбец повторяется: "},
    {"The first line must have column titles, with at least \"Item\".",
     "Prima linie trebuie să conțină titlurile coloanelor, cel puțin „Articol”.",
     "В первой строке должны быть названия столбцов, как минимум «Товар»."},
    {"The file is not in UTF-8. Save it again as \"CSV UTF-8\".",
     "Fișierul nu este în UTF-8. Salvați-l din nou ca „CSV UTF-8”.",
     "Файл не в кодировке UTF-8. Сохраните его как «CSV UTF-8»."},
    {"Nothing to import: everything in this file is already here.",
     "Nimic de importat: tot ce este în fișier există deja.",
     "Нечего импортировать: всё из этого файла уже есть."},
    {"New: ", "Noi: ", "Новых: "},
    {"     Changed: ", "     Modificate: ", "     Изменено: "},
    {"     Same: ", "     La fel: ", "     Без изменений: "},
    {"Import this file?", "Importați acest fișier?", "Импортировать этот файл?"},
    {"E&xit", "&Ieșire", "&Выход"},
    {"&Stock", "&Stocuri", "&Склад"},
    {"&Items", "&Articole", "&Товары"},
    {"&Movements", "&Mișcări", "&Движение"},
    {"&To buy", "De &cumpărat", "&Купить"},
    {"Stock &count", "&Inventariere", "&Пересчёт"},
    {"&Reports", "&Rapoarte", "&Отчёты"},
    {"&Stock value", "&Valoarea stocului", "&Стоимость запасов"},
    {"&Graph", "&Grafic", "&График"},
    {"&Window", "F&ereastră", "&Окно"},
    {"&Cascade", "&Cascadă", "&Каскадом"},
    {"Close &all", "Închide &toate", "&Закрыть все"},
    {"Loo&k", "As&pect", "&Вид"},
    {"Lan&guage", "Li&mbă", "&Язык"},
    {"&Help", "Aj&utor", "&Справка"},
    {"&About", "&Despre", "&О программе"},
    {"Count", "Inventar", "Пересчёт"},
    {"Report", "Raport", "Отчёт"},
};

static const char *T(const char *en) {
    if (lang != EN)
        for (auto &t : TEXTS)
            if (!strcmp(t.en, en)) return lang == RO ? t.ro : t.ru;
    return en;
}

// The language and the look are kept in ~/.config/pohreb (plain text).
static fs::path config_file(const char *name, const char *program = "pohreb") {
    const char *x = getenv("XDG_CONFIG_HOME"), *h = getenv("HOME");
    return (x && *x ? fs::path(x) : fs::path(h ? h : ".") / ".config") / program / name;
}
static string read_config(const char *name) {
    string s;
    for (const char *program : {"pohreb", "beshi"}) {      // the old name comes second
        std::ifstream in(config_file(name, program));
        if (std::getline(in, s) && !s.empty()) return s;
    }
    return "";
}
static void write_config(const char *name, const string &value) {
    fs::create_directories(config_file(name).parent_path());
    std::ofstream o(config_file(name));
    o << value << '\n';
    o.close();
    if (!o) throw Error(T("Could not write ") + config_file(name).string());
}
static void load_language() {
    string s = read_config("language");
    if (s.empty())
        for (const char *v : {"LC_ALL", "LC_MESSAGES", "LANG"})
            if (const char *e = getenv(v)) if (*e) { s = e; break; }
    lang = s.compare(0, 2, "ro") == 0 ? RO : s.compare(0, 2, "ru") == 0 ? RU : EN;
}

// ------------------------------------------------------------- text helpers
static string trim(const string &s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    return a == string::npos ? "" : s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}

// Lower case without Romanian diacritics, for searching and sorting.
static string plain(const string &s) {
    string o(s.size() * 3 + 1, 0);
    o.resize(fl_utf_tolower((const unsigned char *)s.c_str(), (int)s.size(), &o[0]));
    static const char *const letters[][2] = {{"ă", "a"}, {"â", "a"}, {"î", "i"}, {"ș", "s"},
                                             {"ş", "s"}, {"ț", "t"}, {"ţ", "t"}};
    for (auto &l : letters)
        for (size_t p; (p = o.find(l[0])) != string::npos;) o.replace(p, strlen(l[0]), l[1]);
    return o;
}

// Accepts 1234.56, 1234,56, 1,234.56, 1.234,56 and 1 234,56.
static Number parse_number(const string &text) {
    string s;
    for (size_t i = 0; i < text.size(); i++) {
        if (!text.compare(i, 2, "\xC2\xA0")) i++;                 // no-break space
        else if (!strchr(" \t\r\n", text[i])) s += text[i];
    }
    if (s.empty()) return 0;
    string bad = T("Not a valid number: ") + s;
    bool neg = s[0] == '-';
    if (s[0] == '-' || s[0] == '+') s.erase(0, 1);
    size_t dot = s.rfind('.'), comma = s.rfind(','), dec = string::npos;
    if (dot != string::npos && comma != string::npos) dec = std::max(dot, comma);
    else if (dot != string::npos && s.find('.') == dot) dec = dot;
    else if (comma != string::npos && s.find(',') == comma &&
             (s.size() - comma <= 3 || lang != EN)) dec = comma;
    string whole = s.substr(0, dec), part = dec == string::npos ? "" : s.substr(dec + 1), digits;
    char group = 0;
    size_t run = 0;
    for (char c : whole) {
        if (c == '.' || c == ',') {
            if ((group && (c != group || run != 3)) || !run || run > 3 ||
                (dec != string::npos && c == s[dec])) throw Error(bad);
            group = c;
            run = 0;
        } else if (c >= '0' && c <= '9') { digits += c; run++; }
        else throw Error(bad);
    }
    if ((group && run != 3) || digits.size() + part.size() == 0 ||
        part.find_first_not_of("0123456789") != string::npos) throw Error(bad);
    if (part.size() > 2) throw Error(T("Use at most 2 decimal places: ") + s);
    if (digits.size() > 8) throw Error(T("Number is too large: ") + s);
    part.resize(2, '0');
    Number v = atoll((digits + part).c_str());
    return neg ? -v : v;
}

// The data file always uses 1234.56. The screen follows the language.
enum { FOR_FILE, FOR_EDIT, FOR_SCREEN };
static string number(Number v, int how = FOR_SCREEN) {
    Number a = v < 0 ? -v : v;
    string s = std::to_string(a / 100);
    const char *sep = lang == RO ? "." : lang == RU ? "\xC2\xA0" : ",";
    if (how == FOR_SCREEN) for (int i = (int)s.size() - 3; i > 0; i -= 3) s.insert(i, sep);
    char part[8];
    snprintf(part, sizeof part, "%c%02d", how == FOR_FILE || lang == EN ? '.' : ',', (int)(a % 100));
    return (v < 0 ? "-" : "") + s + part;
}

static int month_days(int y, int m) {
    static const int d[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return m == 2 && ((y % 4 == 0 && y % 100) || y % 400 == 0) ? 29 : d[m - 1];
}

static string ymd(int y, int m, int d) {
    char b[40];
    snprintf(b, sizeof b, "%04d-%02d-%02d", y, m, d);
    return b;
}

static string parse_date(const string &text) {
    string s = trim(text);
    bool ok = s.size() == 10 && s[4] == '-' && s[7] == '-';
    for (int i = 0; ok && i < 10; i++)
        if (i != 4 && i != 7 && (s[i] < '0' || s[i] > '9')) ok = false;
    if (ok) {
        int y = atoi(s.c_str()), m = atoi(s.c_str() + 5), d = atoi(s.c_str() + 8);
        ok = y >= 1 && m >= 1 && m <= 12 && d >= 1 && d <= month_days(y, m);
    }
    if (!ok) throw Error(T("Date must be YYYY-MM-DD: ") + s);
    return s;
}

static string today() {
    time_t t = time(nullptr);
    tm d = *localtime(&t);
    return ymd(d.tm_year + 1900, d.tm_mon + 1, d.tm_mday);
}

static string escape(const string &s) {
    string o;
    for (char c : s) {
        if (c == '\\') o += "\\\\";
        else if (c == '|') o += "\\|";
        else if (c == '\n') o += "\\n";
        else if (c != '\r') o += c;
    }
    return o;
}

static vector<string> split_fields(const string &line) {
    vector<string> f;
    string cur;
    for (size_t i = 0; i < line.size(); i++) {
        if (line[i] == '\\' && i + 1 < line.size()) {
            i++;
            cur += line[i] == 'n' ? '\n' : line[i];
        } else if (line[i] == '|') {
            f.push_back(trim(cur));
            cur.clear();
        } else cur += line[i];
    }
    f.push_back(trim(cur));
    return f;
}

// --------------------------------------------------------------- data layer
// Quantities and prices are both kept in hundredths: 1.50 is 150.
static string quantity(Number v, int how = FOR_SCREEN) {
    string s = number(v, how);
    if (s.compare(s.size() - 2, 2, "00") == 0) s.erase(s.size() - 3);
    else if (s.back() == '0') s.pop_back();
    return s;
}
static Number cost(Number qty, Number price) {
    __int128 v = (__int128)qty * price;
    return Number((v + (v < 0 ? -50 : 50)) / 100);
}
static Number parse_positive(const string &text) {
    Number v = parse_number(text);
    if (v < 0) throw Error(T("The value cannot be negative."));
    return v;
}

struct Item {
    int id = 0;
    string name, category, location, unit;
    Number minimum = 0, price = 0;
    string code, note;
};
// "in" and "out" change the stock; "count" sets it to what was really found.
static const char *const TYPES[] = {"in", "out", "count"};
enum { IN, OUT, COUNTED };
struct Move {
    int id = 0;
    string date, item;
    int type = IN;
    Number qty = 0;
    string who, note;
    void apply(Number &stock) const {
        if (type == COUNTED) stock = qty;
        else stock += type == IN ? qty : -qty;
    }
};
typedef std::map<string, Number> Totals;

static const vector<string> HEADER = {
    "# Pohreb data file (UTF-8 plain text)",
    "# ITEM | name | category | location | unit | minimum | price | code | note",
    "# MOVE | date | item | in, out or count | quantity | from / to | note",
    "# 'count' sets the stock to the counted quantity.",
    "# Inside a field: \\| is a pipe, \\n a new line, \\\\ a backslash."};

struct Store {
    string path;
    vector<Item> items;
    vector<Move> moves;
    vector<string> comments;
    string stamp;

    static int next_id() { static int n = 0; return ++n; }

    static string file_stamp(const string &p) {
        struct stat s;
        if (stat(p.c_str(), &s)) return "";
        std::ostringstream o;
        o << s.st_mtim.tv_sec << '.' << s.st_mtim.tv_nsec << ' ' << s.st_size << ' ' << s.st_ino;
        return o.str();
    }

    Item *item(const string &name) {
        for (auto &i : items) if (i.name == name) return &i;
        return nullptr;
    }
    Item *item(int id) {
        for (auto &i : items) if (i.id == id) return &i;
        return nullptr;
    }
    Move *move(int id) {
        for (auto &m : moves) if (m.id == id) return &m;
        return nullptr;
    }
    Totals stock() const {
        Totals t;
        for (auto &m : moves) m.apply(t[m.item]);
        return t;
    }

    static Store open(const string &file) {
        Store s;
        s.path = fs::weakly_canonical(fs::absolute(file)).string();
        if (fs::exists(s.path)) s.load();
        else s.save();
        return s;
    }

    void load() {
        stamp = file_stamp(path);
        std::ifstream in(path);
        if (!in || !fs::is_regular_file(path)) throw Error(T("Cannot read ") + path);
        string line;
        for (int no = 1; std::getline(in, line); no++) {
            string s = trim(line);
            if (s.empty()) continue;
            if (s[0] == '#') {
                if (s == "# Beshi data file (UTF-8 plain text)") continue;      // old name
                if (std::find(HEADER.begin(), HEADER.end(), s) == HEADER.end()) comments.push_back(s);
                continue;
            }
            vector<string> p = split_fields(line);
            try {
                if (p[0] == "ITEM" && p.size() == 9 && !p[1].empty()) {
                    if (item(p[1])) throw Error(T("duplicate item"));
                    items.push_back({next_id(), p[1], p[2], p[3], p[4], parse_positive(p[5]),
                                     parse_positive(p[6]), p[7], p[8]});
                } else if (p[0] == "MOVE" && p.size() == 7) {
                    int type = int(std::find(std::begin(TYPES), std::end(TYPES), p[3]) - std::begin(TYPES));
                    if (type > COUNTED) throw Error(T("type must be in, out or count"));
                    moves.push_back({next_id(), parse_date(p[1]), p[2], type, parse_positive(p[4]), p[5], p[6]});
                } else throw Error(T("unknown record or wrong number of fields"));
            } catch (const Error &e) {
                throw Error(path + T("\nLine ") + std::to_string(no) + ": " + e.what());
            }
        }
        if (in.bad()) throw Error(T("Error while reading ") + path);
        for (auto &m : moves)
            if (!item(m.item)) throw Error(path + "\nMOVE " + m.date + T("\nUnknown item: ") + m.item);
        sort();
    }

    void sort() {
        std::stable_sort(moves.begin(), moves.end(),
                         [](const Move &a, const Move &b) { return a.date < b.date; });
        std::stable_sort(items.begin(), items.end(),
                         [](const Item &a, const Item &b) { return plain(a.name) < plain(b.name); });
    }

    void save() {
        sort();
        std::ostringstream o;
        for (auto &h : HEADER) o << h << '\n';
        for (auto &c : comments) o << c << '\n';
        o << '\n';
        for (auto &i : items)
            o << "ITEM | " << escape(i.name) << " | " << escape(i.category) << " | " << escape(i.location)
              << " | " << escape(i.unit) << " | " << quantity(i.minimum, FOR_FILE) << " | "
              << number(i.price, FOR_FILE) << " | " << escape(i.code) << " | " << escape(i.note) << '\n';
        o << '\n';
        for (auto &m : moves)
            o << "MOVE | " << m.date << " | " << escape(m.item) << " | " << TYPES[m.type] << " | "
              << quantity(m.qty, FOR_FILE) << " | " << escape(m.who) << " | " << escape(m.note) << '\n';
        string data = o.str();

        // Write a temporary file first, so a crash cannot damage the data.
        fs::path dir = fs::path(path).parent_path();
        fs::create_directories(dir);
        string tmp = (dir / ".pohreb-XXXXXX").string();
        int fd = mkstemp(&tmp[0]);
        if (fd < 0) throw Error(T("Cannot write in ") + dir.string() + ": " + strerror(errno));
        bool ok = true;
        for (size_t done = 0; ok && done < data.size();) {
            ssize_t n = write(fd, data.data() + done, data.size() - done);
            if (n < 0 && errno == EINTR) continue;
            if (n <= 0) ok = false; else done += n;
        }
        struct stat st;
        if (ok && !stat(path.c_str(), &st)) ok = !fchmod(fd, st.st_mode & 07777);
        if (ok) ok = !fsync(fd);
        int err = errno;
        if (close(fd) && ok) { ok = false; err = errno; }
        try {
            if (!ok) throw Error(string(T("Cannot save: ")) + strerror(err));
            if (fs::exists(path))
                fs::copy_file(path, path + ".bak", fs::copy_options::overwrite_existing);
            fs::rename(tmp, path);
        } catch (...) {
            unlink(tmp.c_str());
            throw;
        }
        stamp = file_stamp(path);
    }
};

// ---------------------------------------------------------------- app state
static const Fl_Color ACCENT = fl_rgb_color(112, 0, 40), DESKTOP = fl_rgb_color(168, 152, 124),
                      PAPER = fl_rgb_color(246, 240, 226), GREEN = fl_rgb_color(0, 120, 0),
                      RED = fl_rgb_color(200, 0, 0);
// ------------------------------------------------------------------- looks
// The windows, buttons and icons can imitate several old systems. All of it is
// drawn here by code; there are no original pictures or logos.
enum { WIN311, WIN95, WINXP, MAC7, NEXT, KDE2, GNOME1, CDE, NLOOKS };
enum { ICON_COLOR, ICON_SOFT, ICON_GREY, ICON_MONO };
static int look_id = WIN311;

struct Look {
    const char *name;
    uchar face[3];                               // buttons and window background
    Fl_Color desktop, accent, stripe;            // stripe: every second row of a list
    Fl_Color title[2], title_text;               // gradient from left to right, or top to bottom
    Fl_Color idle[2], idle_text;                 // the same for windows in the background
    Fl_Color menu;
    int icons, bar;                              // bar: height of the title bar, up to 24
    bool flat_tools;
};
static Fl_Color rgb(int c) { return fl_rgb_color(uchar(c >> 16), uchar(c >> 8), uchar(c)); }
static const Look LOOKS[NLOOKS] = {
    {"Windows 3.11", {192, 192, 192}, DESKTOP, ACCENT, PAPER, {ACCENT, ACCENT}, FL_WHITE,
     {rgb(0x808080), rgb(0x808080)}, FL_WHITE, FL_WHITE, ICON_COLOR, 18, false},
    {"Windows 95", {192, 192, 192}, rgb(0x008080), rgb(0x000080), FL_WHITE, {rgb(0x000080), rgb(0x000080)}, FL_WHITE,
     {rgb(0x808080), rgb(0x808080)}, rgb(0xC0C0C0), rgb(0xC0C0C0), ICON_COLOR, 18, false},
    {"Windows XP", {236, 233, 216}, rgb(0x3A6EA5), rgb(0x316AC5), rgb(0xF4F7FC), {rgb(0x3C8CF8), rgb(0x0050D8)}, FL_WHITE,
     {rgb(0xA8C0EC), rgb(0x7A96DF)}, rgb(0xE4ECFA), rgb(0xECE9D8), ICON_SOFT, 24, true},
    {"Mac System 7", {222, 222, 222}, rgb(0x808080), FL_BLACK, FL_WHITE, {FL_WHITE, FL_WHITE}, FL_BLACK,
     {FL_WHITE, FL_WHITE}, rgb(0x909090), FL_WHITE, ICON_MONO, 18, false},
    {"NeXTSTEP", {170, 170, 170}, rgb(0x555577), rgb(0x555555), rgb(0xEEEEEE), {FL_BLACK, FL_BLACK}, FL_WHITE,
     {rgb(0x7C7C7C), rgb(0x7C7C7C)}, FL_WHITE, rgb(0xAAAAAA), ICON_GREY, 20, false},
    {"KDE 2", {222, 222, 222}, rgb(0x3B6A93), rgb(0x0A5F89), rgb(0xEEF6FF), {rgb(0x0A5F89), rgb(0x86BBD8)}, FL_WHITE,
     {rgb(0x9A9A9A), rgb(0xCFCFCF)}, rgb(0xEEEEEE), rgb(0xDEDEDE), ICON_SOFT, 20, true},
    {"GNOME 1", {214, 214, 214}, rgb(0x356A6A), rgb(0x00009C), rgb(0xF0F0F0), {rgb(0x8A9CC8), rgb(0x4A5A8C)}, FL_WHITE,
     {rgb(0xC4C4C4), rgb(0x9A9A9A)}, rgb(0x505050), rgb(0xD6D6D6), ICON_SOFT, 20, true},
    {"CDE / Motif", {174, 178, 195}, rgb(0x5D7A8C), rgb(0x3F5F8F), rgb(0xE8EAF0), {rgb(0xB24D7A), rgb(0xB24D7A)}, FL_WHITE,
     {rgb(0x9397A5), rgb(0x9397A5)}, FL_BLACK, rgb(0xAEB2C3), ICON_COLOR, 20, false},
};
static const Look &look() { return LOOKS[look_id]; }

static void gradient(int x, int y, int w, int h, Fl_Color a, Fl_Color b, bool down) {
    int n = down ? h : w;
    for (int i = 0; i < n; i++) {
        fl_color(fl_color_average(b, a, float(i) / std::max(1, n - 1)));
        if (down) fl_rectf(x, y + i, w, 1); else fl_rectf(x + i, y, 1, h);
    }
}
// Two edge lines: light from the top left, or the opposite when sunken.
static void bevel(int x, int y, int w, int h, Fl_Color light, Fl_Color dark, int width = 1) {
    for (int i = 0; i < width; i++, x++, y++, w -= 2, h -= 2) {
        fl_color(light);
        fl_rectf(x, y, w, 1);
        fl_rectf(x, y, 1, h);
        fl_color(dark);
        fl_rectf(x, y + h - 1, w, 1);
        fl_rectf(x + w - 1, y, 1, h);
    }
}
static void round_border(int x, int y, int w, int h, Fl_Color c) {
    fl_color(c);
    fl_rectf(x + 2, y, w - 4, 1);
    fl_rectf(x + 2, y + h - 1, w - 4, 1);
    fl_rectf(x, y + 2, 1, h - 4);
    fl_rectf(x + w - 1, y + 2, 1, h - 4);
    for (int i : {0, 1})
        for (int j : {0, 1}) fl_point(i ? x + w - 2 : x + 1, j ? y + h - 2 : y + 1);
}

// Replacements for the FLTK boxes that draw buttons, fields and headings.
static void up_box(int x, int y, int w, int h, Fl_Color c) {
    Fl_Color light = fl_color_average(FL_WHITE, c, .7f), dark = fl_color_average(FL_BLACK, c, .4f);
    if (w < 6 || h < 6) { fl_color(c); fl_rectf(x, y, w, h); return; }
    if (look_id == CDE) {
        fl_color(c);
        fl_rectf(x, y, w, h);
        bevel(x, y, w, h, light, dark, 2);
        return;
    }
    if (look_id == MAC7) { fl_color(FL_WHITE); fl_rectf(x + 1, y + 1, w - 2, h - 2); }
    else gradient(x + 1, y + 1, w - 2, h - 2, fl_color_average(FL_WHITE, c, .9f), fl_color_average(FL_BLACK, c, .06f), true);
    round_border(x, y, w, h, look_id == MAC7 ? FL_BLACK : look_id == WINXP ? rgb(0x003C74) : dark);
}
static void down_box(int x, int y, int w, int h, Fl_Color c) {
    fl_color(c);
    fl_rectf(x, y, w, h);
    if (look_id == CDE) bevel(x, y, w, h, fl_color_average(FL_BLACK, FL_GRAY, .4f), fl_color_average(FL_WHITE, FL_GRAY, .7f), 2);
    else { fl_color(look_id == MAC7 ? FL_BLACK : look_id == WINXP ? rgb(0x7F9DB9) : rgb(0x808080)); fl_rect(x, y, w, h); }
}
static void down_frame(int x, int y, int w, int h, Fl_Color) {
    fl_color(look_id == MAC7 ? FL_BLACK : look_id == WINXP ? rgb(0x7F9DB9) : rgb(0x808080));
    fl_rect(x, y, w, h);
    fl_color(FL_WHITE);
    fl_rect(x + 1, y + 1, w - 2, h - 2);
}
static void thin_up_box(int x, int y, int w, int h, Fl_Color c) {
    fl_color(c);
    fl_rectf(x, y, w, h);
    if (look_id == MAC7) { fl_color(FL_BLACK); fl_rectf(x, y + h - 1, w, 1); fl_rectf(x + w - 1, y, 1, h); }
    else bevel(x, y, w, h, fl_color_average(FL_WHITE, c, .7f), fl_color_average(FL_BLACK, c, .25f));
}

static void apply_look() {
    struct Box { Fl_Boxtype type; Fl_Box_Draw_F *ours, *fltk; };
    static Box boxes[] = {{FL_UP_BOX, up_box, nullptr}, {FL_DOWN_BOX, down_box, nullptr},
                          {FL_DOWN_FRAME, down_frame, nullptr}, {FL_THIN_UP_BOX, thin_up_box, nullptr}};
    bool ours = look_id == WINXP || look_id == MAC7 || look_id == KDE2 || look_id == CDE;
    for (auto &b : boxes) {
        if (!b.fltk) b.fltk = Fl::get_boxtype(b.type);
        Fl::set_boxtype(b.type, ours ? b.ours : b.fltk, Fl::box_dx(b.type), Fl::box_dy(b.type),
                        Fl::box_dw(b.type), Fl::box_dh(b.type));
    }
    const Look &l = look();
    Fl::background(l.face[0], l.face[1], l.face[2]);
    uchar r, g, b;
    Fl::get_color(l.accent, r, g, b);
    Fl::set_color(FL_SELECTION_COLOR, r, g, b);
}

static Store db;
static string cur_item;     // the item shown in Movements; empty means all

struct Child;
static vector<Child *> wins;
static Child *active_child = nullptr;
static Fl_Window *desk;
static Fl_Double_Window *root;
static Fl_Box *status;

static void refresh_all();
static void bring_to_front(Child *c);
enum { ITEMS, MOVES, BUY, COUNT, REPORT, GRAPH, NWIN };
static void open_window(int which);
static void layout_icons();
static void activate_next();

// FLTK gives '@' (and '&' in menus) a special meaning in labels.
static string lbl(const string &s, bool menu = false) {
    string o;
    for (char c : s) {
        o += c;
        if (c == '@' || (menu && c == '&')) o += c;
    }
    return o;
}

static void error(const string &m) { fl_close = T("Close");
    fl_alert("%s", lbl(m).c_str()); }
static bool confirm(const string &m) { return fl_choice("%s", T("Cancel"), "OK", nullptr, lbl(m).c_str()) == 1; }

// Apply a change and save it. Returns true once it is on disk.
static bool commit(const std::function<void()> &change) {
    if (Store::file_stamp(db.path) != db.stamp) {
        error(T("The data file was changed by another program. Nothing was saved.\n"
                "Use File > Reload from disk, then try again."));
        return false;
    }
    Store before = db;
    string before_item = cur_item;
    change();
    try {
        db.save();
    } catch (const std::exception &e) {
        db = before;
        cur_item = before_item;
        error(e.what());
        refresh_all();
        return false;
    }
    refresh_all();
    return true;
}

// Run an action and show any Error as a message box.
static void on(Fl_Widget *w, std::function<void()> f) {
    w->callback([](Fl_Widget *, void *p) {
        try { (*(std::function<void()> *)p)(); }
        catch (const std::exception &e) { error(e.what()); }
    }, new std::function<void()>(std::move(f)));
}

// ------------------------------------------------------------------ widgets
struct Choice : Fl_Choice {
    vector<string> names, labels;
    vector<Fl_Menu_Item> items;
    Choice(int x, int y, int w, int h, const char *l = nullptr) : Fl_Choice(x, y, w, h, l) {}
    void set(const vector<string> &n) {
        if (n == names) return;
        string cur = get();
        names = n;
        labels.clear();
        for (auto &s : names) labels.push_back(s.empty() ? T("(none)") : lbl(s, true));
        items.assign(names.size() + 1, Fl_Menu_Item());
        memset((void *)items.data(), 0, items.size() * sizeof(Fl_Menu_Item));
        for (size_t i = 0; i < names.size(); i++) {
            items[i].text = labels[i].c_str();
            items[i].labelsize_ = FL_NORMAL_SIZE;
        }
        menu(items.data());
        pick(cur);
    }
    string get() const { return value() < 0 || value() >= (int)names.size() ? "" : names[value()]; }
    void pick(const string &s) {
        auto i = std::find(names.begin(), names.end(), s);
        value(i == names.end() ? (names.empty() ? -1 : 0) : int(i - names.begin()));
        redraw();
    }
};

struct Column { const char *title; int width; Fl_Align align; };

struct Table : Fl_Table_Row {
    struct Row { vector<string> cells; int id = 0; Fl_Color color = FL_BLACK; };
    vector<Column> columns;
    vector<Row> data;
    int flex, selected = -1;
    bool stripes = false;
    std::function<void(int)> click, twice;

    Table(int x, int y, int w, int h, vector<Column> c, int flex)
        : Fl_Table_Row(x, y, w, h), columns(std::move(c)), flex(flex) {
        end();
        type(SELECT_SINGLE);
        box(FL_DOWN_FRAME);     // a filled box would hide the scrollbar
        color(FL_WHITE);
        cols((int)columns.size());
        col_header(1);
        col_header_height(22);
        when(FL_WHEN_RELEASE);
        fit();
        on(this, [this] {
            if (Fl::event() != FL_RELEASE) return;      // FLTK also calls this on press
            if (callback_context() != CONTEXT_CELL || callback_row() >= (int)data.size()) return;
            selected = callback_row();
            bool dbl = Fl::event_clicks() > 0;
            if (dbl && twice) twice(selected);
            else if (click) click(selected);
        });
    }
    void fit() {
        int rest = w() - 22;
        for (int i = 0; i < (int)columns.size(); i++)
            if (i != flex) { col_width(i, columns[i].width); rest -= columns[i].width; }
        col_width(flex, std::max(60, rest));
    }
    void resize(int x, int y, int w, int h) override { Fl_Table_Row::resize(x, y, w, h); fit(); }
    void set(vector<Row> d, bool to_end = false) {
        int keep = selected >= 0 && selected < (int)data.size() ? data[selected].id : 0;
        data = std::move(d);
        rows((int)data.size());
        row_height_all(21);
        unselect();
        for (int i = 0; keep && i < (int)data.size(); i++)
            if (data[i].id == keep) { selected = i; select_row(i); }
        if (to_end && selected < 0 && !data.empty()) row_position((int)data.size() - 1);
        redraw();
    }
    void select(int row) { selected = row; select_all_rows(0); select_row(row); redraw(); }
    void unselect() { selected = -1; select_all_rows(0); redraw(); }
    void draw_cell(TableContext c, int R, int C, int X, int Y, int W, int H) override {
        if (c == CONTEXT_COL_HEADER) {
            fl_push_clip(X, Y, W, H);
            fl_draw_box(FL_THIN_UP_BOX, X, Y, W, H, FL_GRAY);
            fl_font(FL_HELVETICA_BOLD, FL_NORMAL_SIZE);
            fl_color(FL_BLACK);
            fl_draw(T(columns[C].title), X + 4, Y, W - 8, H, columns[C].align, nullptr, 0);
            fl_pop_clip();
        } else if (c == CONTEXT_CELL && R < (int)data.size()) {
            bool sel = row_selected(R);
            fl_push_clip(X, Y, W, H);
            fl_color(sel ? look().accent : stripes && R % 2 ? look().stripe : FL_WHITE);
            fl_rectf(X, Y, W, H);
            fl_color(fl_rgb_color(192, 192, 192));
            fl_line(X + W - 1, Y, X + W - 1, Y + H);
            fl_font(FL_HELVETICA, FL_NORMAL_SIZE);
            fl_color(sel ? FL_WHITE : data[R].color);
            if (C < (int)data[R].cells.size())
                fl_draw(data[R].cells[C].c_str(), X + 4, Y, W - 8, H, columns[C].align, nullptr, 0);
            fl_pop_clip();
        }
    }
};

// A window inside the main window, as in Windows 3.x.
enum { MOVE_X = 1, MOVE_Y = 2, GROW_X = 4, GROW_Y = 8 };

struct Child : Fl_Double_Window {
    struct Anchor { Fl_Widget *w; int how, x, y, W, H; };
    vector<Anchor> anchors;
    string caption;
    int w0, h0, mode = 0, dx = 0, dy = 0;
    int nx = 0, ny = 0, nw = 0, nh = 0;
    bool maximized = false, minimized = false;
    int which = 0, pressed = 0;      // pressed: title bar button held down
    bool inside = false;

    Child(const char *t, int W, int H) : Fl_Double_Window(0, 0, W, H), caption(T(t)), w0(W), h0(H) {
        box(FL_FLAT_BOX);
        resizable(nullptr);
    }
    virtual void refresh() = 0;

    template <class T> T *put(T *w, int how = 0) {
        anchors.push_back({w, how, w->x(), w->y(), w->w(), w->h()});
        return w;
    }
    Fl_Button *button(int x, int y, int w, const char *t, std::function<void()> f, int how = 0) {
        auto b = put(new Fl_Button(x, y, w, 26, *t == '@' ? t : T(t)), how);
        b->labelfont(FL_HELVETICA_BOLD);
        on(b, std::move(f));
        return b;
    }
    Fl_Input *input(int x, int y, int w, const char *t, int how = 0, Fl_Align a = FL_ALIGN_LEFT) {
        auto i = put(new Fl_Input(x, y, w, 24, T(t)), how);
        i->align(a);
        return i;
    }
    Fl_Box *text(int x, int y, int w, int h, const char *t, int how = 0,
                 Fl_Align a = FL_ALIGN_LEFT, bool bold = false) {
        auto b = put(new Fl_Box(x, y, w, h, T(t)), how);
        b->align(a | FL_ALIGN_INSIDE);
        if (bold) b->labelfont(FL_HELVETICA_BOLD);
        return b;
    }
    void resize(int X, int Y, int W, int H) override {
        Fl_Double_Window::resize(X, Y, W, H);
        int ex = W - w0, ey = H - h0;
        for (auto &a : anchors)
            a.w->resize(a.x + (a.how & MOVE_X ? ex : 0), a.y + (a.how & MOVE_Y ? ey : 0),
                        a.W + (a.how & GROW_X ? ex : 0), a.H + (a.how & GROW_Y ? ey : 0));
        redraw();
    }
    void maximize() {
        if (!maximized) { nx = x(); ny = y(); nw = w(); nh = h(); }
        maximized = !maximized;
        if (maximized) resize(0, 0, std::max(w0, desk->w()), std::max(h0, desk->h()));
        else resize(nx, ny, nw, nh);
    }
    void close() { hide(); minimized = false; activate_next(); }
    void minimize() { hide(); minimized = true; layout_icons(); activate_next(); }

    // Title bar buttons. Their places and shapes depend on the look.
    enum { NONE, CONTROL, MINIMIZE, MAXIMIZE };
    struct Spot { int x, y, size; };
    Spot spot(int b) const {
        const int r = w();
        switch (look_id) {
            case WIN311: case CDE: {
                int s = look_id == CDE ? 20 : 18;
                return {b == CONTROL ? 4 : b == MINIMIZE ? r - 5 - 2 * s : r - 4 - s, 4, s};
            }
            case MAC7: if (b == MINIMIZE) return {0, 0, 0};             // double click on the title
                return {b == CONTROL ? 13 : r - 24, 8, 11};
            case NEXT: if (b == MAXIMIZE) return {0, 0, 0};             // double click on the title
                return {b == MINIMIZE ? 7 : r - 22, 6, 15};
            case WINXP: return {b == CONTROL ? r - 25 : b == MAXIMIZE ? r - 47 : r - 69, 4, 20};
            case WIN95: return {b == CONTROL ? r - 21 : b == MAXIMIZE ? r - 38 : r - 53, 6, 15};
            default: return {b == CONTROL ? r - 22 : b == MAXIMIZE ? r - 40 : r - 58, 6, 16};
        }
    }
    int title_end() const { return look().bar + 6; }
    int button_at(int ex, int ey) const {
        for (int b : {CONTROL, MINIMIZE, MAXIMIZE}) {
            Spot s = spot(b);
            if (ex >= s.x && ex < s.x + s.size && ey >= s.y && ey < s.y + s.size) return b;
        }
        return NONE;
    }
    // The signs on the buttons, inside a square of the given size.
    void sign(int b, int x, int y, int size, Fl_Color c) const {
        fl_color(c);
        if (b == CONTROL) {
            for (int i = 0; i < size; i++) {
                fl_rectf(x + i, y + i, 2, 1);
                fl_rectf(x + size - 1 - i, y + i, 2, 1);
            }
        } else if (b == MINIMIZE) fl_rectf(x, y + size - 2, size - 2, 2);
        else if (maximized) {
            fl_rect(x + 2, y, size - 2, size - 3);
            fl_rectf(x + 2, y, size - 2, 2);
            fl_rectf(x, y + 3, size - 2, size - 3);
            Fl_Color hole = look_id == WINXP ? look().title[1] : FL_GRAY;
            fl_color(hole);
            fl_rectf(x + 1, y + 5, size - 4, size - 6);
        } else { fl_rect(x, y, size, size); fl_rectf(x, y, size, 2); }
    }
    void draw_button(int b) const {
        const Fl_Color grey = FL_GRAY, dark = fl_color_average(FL_BLACK, FL_GRAY, .4f);
        Spot s = spot(b);
        if (!s.size) return;
        int X = s.x, Y = s.y, S = s.size;
        bool down = pressed == b && inside;
        switch (look_id) {
        case WIN311:
            fl_color(b == CONTROL && down ? FL_BLACK : grey);
            fl_rectf(X, Y, 18, 18);
            if (b == CONTROL) {              // flat box with a small white bar and its shadow
                fl_color(dark);
                fl_rectf(X + 6, Y + 8, 8, 3);
                fl_color(down ? FL_WHITE : FL_BLACK);
                fl_rectf(X + 5, Y + 7, 8, 3);
                fl_color(down ? FL_BLACK : FL_WHITE);
                fl_rectf(X + 6, Y + 8, 6, 1);
                return;
            }
            if (down) bevel(X, Y, 18, 18, dark, grey);
            else {
                bevel(X, Y, 18, 18, FL_WHITE, dark);
                fl_rectf(X + 1, Y + 16, 16, 1);
                fl_rectf(X + 16, Y + 1, 1, 16);
            }
            {
                fl_color(FL_BLACK);
                int cx = X + 8 + down, cy = Y + down;
                auto up = [&](int y) { for (int i = 0; i < 4; i++) fl_rectf(cx - i, cy + y + i, 2 * i + 1, 1); };
                auto dn = [&](int y) { for (int i = 0; i < 4; i++) fl_rectf(cx - 3 + i, cy + y + i, 7 - 2 * i, 1); };
                if (b == MINIMIZE) dn(7);
                else if (!maximized) up(7);
                else { up(3); dn(10); }
            }
            return;
        case WINXP: {
            Fl_Color c = b == CONTROL ? rgb(0xD8492C) : rgb(0x3C72E8);
            if (active_child != this) c = fl_color_average(c, look().idle[1], .5f);
            gradient(X + 1, Y + 1, S - 2, S - 2, fl_color_average(FL_WHITE, c, down ? .1f : .45f), c, true);
            round_border(X, Y, S, S, FL_WHITE);
            sign(b, X + (b == CONTROL ? 5 : 6), Y + 5, 9, FL_WHITE);
            return;
        }
        case MAC7:
            if (active_child != this) return;
            fl_color(FL_WHITE);
            fl_rectf(X - 1, Y - 1, S + 2, S + 2);
            fl_color(FL_BLACK);
            fl_rect(X, Y, S, S);
            if (b == MAXIMIZE) fl_rect(X, Y, 7, 7);
            if (down) { fl_line(X, Y, X + S - 1, Y + S - 1); fl_line(X + S - 1, Y, X, Y + S - 1); }
            return;
        case CDE:
            fl_color(active_child == this ? look().title[0] : look().idle[0]);
            fl_rectf(X, Y, S, S);
            {
                Fl_Color l = fl_color_average(FL_WHITE, look().title[0], .6f), d = fl_color_average(FL_BLACK, look().title[0], .5f);
                if (active_child != this) { l = FL_WHITE; d = dark; }
                bevel(X, Y, S, S, down ? d : l, down ? l : d);
                if (b == CONTROL) bevel(X + 5, Y + 8, 10, 4, l, d);
                else if (b == MINIMIZE) bevel(X + 8, Y + 8, 4, 4, l, d);
                else bevel(X + 5, Y + 5, 10, 10, maximized ? d : l, maximized ? l : d);
            }
            return;
        default:                              // Windows 95, NeXTSTEP, KDE 2 and GNOME 1
            fl_color(grey);
            fl_rectf(X, Y, S, S);
            bevel(X, Y, S, S, down ? dark : FL_WHITE, down ? FL_WHITE : look_id == KDE2 ? dark : FL_BLACK);
            if (look_id == NEXT && b == MINIMIZE) {
                fl_color(FL_BLACK);
                fl_rect(X + 4, Y + 4, 7, 7);
                fl_rectf(X + 4, Y + 4, 7, 2);
            } else sign(b, X + (S - 8) / 2 + down, Y + (S - 8) / 2 + down, 8, FL_BLACK);
        }
    }
    void draw_title() const {
        const Look &l = look();
        const bool active = active_child == this;
        const Fl_Color *c = active ? l.title : l.idle;
        const int W = w(), H = l.bar;
        // the window frame
        fl_color(FL_BLACK);
        if (look_id == WINXP) {
            fl_color(c[1]);
            for (int i = 0; i < 3; i++) fl_rect(i, i, W - 2 * i, h() - 2 * i);
        } else if (look_id == MAC7) fl_rect(0, 0, W, h());
        else if (look_id == CDE) bevel(0, 0, W, h(), FL_WHITE, fl_color_average(FL_BLACK, FL_GRAY, .5f), 2);
        else if (look_id == KDE2) { fl_rect(0, 0, W, h()); bevel(1, 1, W - 2, h() - 2, FL_WHITE, rgb(0x808080)); }
        else fl_draw_box(FL_UP_FRAME, 0, 0, W, h(), FL_GRAY);
        // the title bar
        int x = 4, y = 4, bw = W - 8, text_x = 26, text_w = W - 71;
        Fl_Align align = FL_ALIGN_CENTER;
        switch (look_id) {
            case WIN311: fl_color(FL_BLACK); fl_rectf(3, 3, W - 6, 20); x = 23; bw = W - 65; break;
            case WINXP: gradient(0, 0, W, 28, c[0], c[1], true); text_x = 10; text_w = W - 85; align = FL_ALIGN_LEFT; break;
            case MAC7: fl_color(FL_WHITE); fl_rectf(1, 1, W - 2, 24); fl_color(FL_BLACK); fl_rectf(0, 25, W, 1);
                if (active) for (int i = 0; i < 6; i++) fl_rectf(4, 8 + 2 * i, W - 8, 1);
                break;
            case GNOME1: gradient(x, y, bw, H, c[0], c[1], true); break;
            default: gradient(x, y, bw, H, c[0], c[1], false);
        }
        if (look_id == WIN311) { fl_color(c[0]); fl_rectf(x, y, bw, H); }
        if (look_id == NEXT) bevel(x, y, bw, H, rgb(0xAAAAAA), rgb(0x555555));
        if (look_id == CDE) bevel(x, y, bw, H, fl_color_average(FL_WHITE, c[0], .6f), fl_color_average(FL_BLACK, c[0], .5f));
        if (look_id == WIN95 || look_id == KDE2) { text_x = 9; text_w = W - 72; align = FL_ALIGN_LEFT; }
        fl_font(FL_HELVETICA_BOLD, FL_NORMAL_SIZE);
        int tw = std::min(text_w, (int)fl_width(caption.c_str()));
        if (look_id == MAC7) { fl_color(FL_WHITE); fl_rectf((W - tw) / 2 - 8, 4, tw + 16, 20); text_x = 40; text_w = W - 80; }
        if (look_id == KDE2 && active) {      // dots between the title and the buttons
            fl_color(fl_color_average(FL_WHITE, c[1], .5f));
            for (int dx = text_x + tw + 10; dx < W - 66; dx += 4)
                for (int dy = 0; dy < 4; dy++) fl_point(dx + dy % 2 * 2, 8 + 4 * dy);
        }
        if (look_id == WINXP && active) { fl_color(rgb(0x0A1883)); fl_draw(caption.c_str(), text_x + 1, 3, text_w, H, align | FL_ALIGN_CLIP, nullptr, 0); }
        fl_color(active ? l.title_text : l.idle_text);
        fl_draw(caption.c_str(), text_x, look_id == WINXP ? 2 : 4, text_w, H, align | FL_ALIGN_CLIP, nullptr, 0);
        for (int b : {CONTROL, MINIMIZE, MAXIMIZE}) draw_button(b);
    }

    void draw() override {
        Fl_Double_Window::draw();
        draw_title();
        fl_color(fl_color_average(FL_BLACK, FL_GRAY, .35f));
        for (int i = 4; i <= 12; i += 4) fl_line(w() - 4 - i, h() - 5, w() - 5, h() - 4 - i);
    }
    int handle(int e) override {
        if (e == FL_PUSH) {
            bring_to_front(this);
            int ex = Fl::event_x(), ey = Fl::event_y();
            pressed = NONE;
            if (int b = button_at(ex, ey)) {
                pressed = b;
                inside = true;
                mode = 3;
                redraw();
                return 1;
            }
            if (ey < title_end()) {
                if (Fl::event_clicks()) {
                    Fl::event_clicks(0);
                    mode = 0;
                    if (look_id == MAC7) minimize(); else maximize();
                }
                else mode = 1;
            } else if (ex > w() - 16 && ey > h() - 16) mode = 2;
            else {
                // Keep the click even when no widget takes it (e.g. empty space
                // between fields): otherwise FLTK passes it on to the window behind.
                mode = 0;
                Fl_Double_Window::handle(e);
                return 1;
            }
            dx = Fl::event_x_root() - (mode == 2 ? w() : x());
            dy = Fl::event_y_root() - (mode == 2 ? h() : y());
            return 1;
        }
        if (e == FL_ENTER || e == FL_MOVE) {
            Fl_Double_Window::handle(e);
            if (Fl::event_y() >= title_end()) return 1;      // the window behind must not see the mouse
            if (Fl::belowmouse() != this) Fl::belowmouse(this);
            int b = button_at(Fl::event_x(), Fl::event_y());
            const char *tip = b == CONTROL ? T("Close") : b == MINIMIZE ? T("Minimize")
                              : b == MAXIMIZE ? T(maximized ? "Restore" : "Maximize") : nullptr;
            Spot s = spot(b ? b : CONTROL);
            Fl_Tooltip::enter_area(this, s.x, s.y, s.size, s.size, tip);
            return 1;
        }
        if (e == FL_DRAG && mode == 3) {
            bool in = button_at(Fl::event_x(), Fl::event_y()) == pressed;
            if (in != inside) { inside = in; redraw(); }
            return 1;
        }
        if (e == FL_RELEASE && mode == 3) {
            int b = inside ? pressed : NONE;
            mode = pressed = 0;
            redraw();
            if (b == CONTROL) close();
            else if (b == MINIMIZE) minimize();
            else if (b == MAXIMIZE) maximize();
            return 1;
        }
        if (e == FL_DRAG && mode) {
            int X = Fl::event_x_root() - dx, Y = Fl::event_y_root() - dy;
            if (maximized) return 1;
            if (mode == 1)
                position(std::min(std::max(X, 60 - w()), desk->w() - 60),
                         std::min(std::max(Y, 0), std::max(0, desk->h() - 28)));
            else resize(x(), y(), std::max(w0, X), std::max(h0, Y));
            return 1;
        }
        if (e == FL_RELEASE && mode) { mode = 0; return 1; }
        return Fl_Double_Window::handle(e);
    }
};

static void bring_to_front(Child *c) {
    active_child = c;
    // FLTK gives mouse clicks to the last child of the desk, not to the window X
    // shows on top, so keep the order of the children the same as on the screen.
    desk->insert(*c, desk->children());
    if (c->shown()) XRaiseWindow(fl_display, fl_xid(c));
    for (auto w : wins) if (w) w->redraw();
}

// A text field with a list of the values used so far.
struct Combo : Fl_Input_Choice {
    vector<string> names, labels;
    vector<Fl_Menu_Item> items;
    Combo(int x, int y, int w, int h, const char *l) : Fl_Input_Choice(x, y, w, h, l) {
        align(FL_ALIGN_TOP_LEFT);
        on(menubutton(), [this] {
            int i = menubutton()->value();
            if (i >= 0 && i < (int)names.size()) value(names[i].c_str());
        });
    }
    void set(const vector<string> &n) {
        if (n == names) return;
        names = n;
        labels.clear();
        for (auto &s : names) labels.push_back(lbl(s, true));
        items.assign(names.size() + 1, Fl_Menu_Item());
        memset((void *)items.data(), 0, items.size() * sizeof(Fl_Menu_Item));
        for (size_t i = 0; i < names.size(); i++) {
            items[i].text = labels[i].c_str();
            items[i].labelsize_ = FL_NORMAL_SIZE;
        }
        menubutton()->menu(items.data());
    }
    string get() const { return trim(value()); }
};

// The different values of one item field, in alphabetical order.
static vector<string> values_of(string Item::*field) {
    std::set<string> s;
    for (auto &i : db.items) if (!(i.*field).empty()) s.insert(i.*field);
    return vector<string>(s.begin(), s.end());
}
static vector<string> with_all(vector<string> v) {
    v.insert(v.begin(), T("(all)"));
    return v;
}
static vector<string> item_names() {
    vector<string> v;
    for (auto &i : db.items) v.push_back(i.name);
    return v;
}

// Saves a change of movements; asks first if some stock would drop below zero.
static bool commit_moves(const std::function<void(Store &)> &change) {
    Store test = db;
    change(test);
    test.sort();
    Totals before = db.stock();
    for (auto &s : test.stock())
        if (s.second < 0 && s.second < before[s.first]) {
            if (!confirm(T("The stock would go below zero. Save anyway?"))) return false;
            break;
        }
    return commit([&] { change(db); });
}

static string past_date(const string &text) {
    string d = parse_date(text);
    if (d > today()) throw Error(T("The date cannot be in the future."));
    return d;
}

// The small window behind "Goods in..." and "Goods out...".
static void ask_move(const Item &item, int type, Number suggested) {
    Fl_Group::current(nullptr);
    Fl_Double_Window win(420, 238, "Pohreb");
    Fl_Box title(12, 8, 396, 22), info(12, 30, 396, 20);
    title.copy_label(lbl(T(type == IN ? "Goods in: " : "Goods out: ") + item.name).c_str());
    title.labelfont(FL_HELVETICA_BOLD);
    info.copy_label(lbl(T("In stock: ") + quantity(db.stock()[item.name]) + " " + item.unit).c_str());
    for (auto b : {&title, &info}) b->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
    Fl_Input date(130, 58, 110, 24, T("Date")), qty(130, 90, 110, 24, T("Quantity")),
        who(130, 122, 276, 24, T("From / to")), note(130, 154, 276, 24, T("Note"));
    Fl_Return_Button ok(166, 194, 130, 28, T("Save"));
    Fl_Button cancel(306, 194, 100, 28, T("Cancel"));
    win.end();
    date.value(today().c_str());
    if (suggested > 0) qty.value(quantity(suggested, FOR_EDIT).c_str());
    on(&cancel, [&] { win.hide(); });
    on(&ok, [&] {
        Move m{Store::next_id(), past_date(date.value()), item.name, type, parse_number(qty.value()),
               trim(who.value()), trim(note.value())};
        if (m.qty <= 0) throw Error(T("Enter a quantity greater than zero."));
        if (commit_moves([&](Store &s) { s.moves.push_back(m); })) win.hide();
    });
    win.position(root->x() + (root->w() - win.w()) / 2, root->y() + (root->h() - win.h()) / 2);
    win.set_modal();
    win.show();
    qty.take_focus();
    while (win.shown()) Fl::wait();
}

// -------------------------------------------------------------------- items
struct Items : Child {
    Table *table;
    Fl_Input *find, *name, *qty, *minimum, *price, *code, *note;
    Choice *by_category, *by_location;
    Fl_Check_Button *low;
    Combo *category, *location, *unit;
    Fl_Button *update_button;
    int editing = 0;
    string shown_qty;      // quantity as it was put in the form

    Items() : Child("Items", 920, 530) {
        find = input(70, 36, 150, "Find:");
        find->when(FL_WHEN_CHANGED);
        by_category = put(new Choice(310, 36, 150, 24, T("Category:")));
        by_location = put(new Choice(530, 36, 150, 24, T("Location:")));
        low = put(new Fl_Check_Button(700, 36, 200, 24, T("Low stock only")));
        for (Fl_Widget *w : {(Fl_Widget *)find, (Fl_Widget *)by_category, (Fl_Widget *)by_location, (Fl_Widget *)low})
            on(w, [this] { refresh(); });
        table = put(new Table(12, 70, 896, 296,
            {{"Item", 200, FL_ALIGN_LEFT}, {"Category", 120, FL_ALIGN_LEFT}, {"Location", 120, FL_ALIGN_LEFT},
             {"Quantity", 88, FL_ALIGN_RIGHT}, {"Unit", 60, FL_ALIGN_LEFT}, {"Minimum", 76, FL_ALIGN_RIGHT},
             {"Price", 84, FL_ALIGN_RIGHT}, {"Value", 100, FL_ALIGN_RIGHT}}, 0), GROW_X | GROW_Y);
        table->stripes = true;
        table->click = [this](int r) { edit(table->data[r].id); };
        table->twice = [this](int r) { edit(table->data[r].id); show_moves(); };

        const int A = FL_ALIGN_TOP_LEFT;
        name = input(12, 392, 300, "Item", MOVE_Y | GROW_X, A);
        category = put(new Combo(320, 392, 180, 24, T("Category")), MOVE_Y | MOVE_X);
        location = put(new Combo(508, 392, 180, 24, T("Location")), MOVE_Y | MOVE_X);
        qty = input(696, 392, 110, "Quantity", MOVE_Y | MOVE_X, A);
        unit = put(new Combo(814, 392, 94, 24, T("Unit")), MOVE_Y | MOVE_X);
        minimum = input(12, 446, 100, "Minimum", MOVE_Y, A);
        price = input(120, 446, 100, "Price", MOVE_Y, A);
        code = input(228, 446, 130, "Code", MOVE_Y, A);
        note = input(366, 446, 542, "Note", MOVE_Y | GROW_X, A);
        for (auto i : {name, qty, minimum, price, code, note}) {
            i->when(FL_WHEN_ENTER_KEY_ALWAYS);
            on(i, [this] { save(editing != 0); });
        }
        button(12, 488, 116, "Goods in...", [this] { ask_move(chosen(), IN, 0); reload(); }, MOVE_Y);
        button(134, 488, 116, "Goods out...", [this] { ask_move(chosen(), OUT, 0); reload(); }, MOVE_Y);
        button(256, 488, 116, "Movements", [this] { show_moves(); }, MOVE_Y);
        button(522, 488, 92, "Add", [this] { save(false); }, MOVE_Y | MOVE_X);
        update_button = button(620, 488, 92, "Update", [this] { save(true); }, MOVE_Y | MOVE_X);
        button(718, 488, 92, "Clear", [this] { clear_form(); }, MOVE_Y | MOVE_X);
        button(816, 488, 92, "Delete", [this] { erase(); }, MOVE_Y | MOVE_X);
        end();
        clear_form();
    }
    void refresh() override {
        by_category->set(with_all(values_of(&Item::category)));
        by_location->set(with_all(values_of(&Item::location)));
        category->set(values_of(&Item::category));
        location->set(values_of(&Item::location));
        vector<string> units = values_of(&Item::unit);
        for (string u : {T("pcs"), "kg", "l"})
            if (std::find(units.begin(), units.end(), u) == units.end()) units.push_back(u);
        unit->set(units);
        if (editing && !db.item(editing)) clear_form();

        Totals stock = db.stock();
        string needle = plain(trim(find->value()));
        vector<Table::Row> rows;
        for (auto &i : db.items) {
            Number q = stock[i.name];
            bool is_low = q < i.minimum;
            if ((low->value() && !is_low) ||
                (by_category->value() > 0 && i.category != by_category->get()) ||
                (by_location->value() > 0 && i.location != by_location->get()) ||
                plain(i.name + "\n" + i.category + "\n" + i.location + "\n" + i.code + "\n" + i.note).find(needle) == string::npos)
                continue;
            Table::Row r;
            r.id = i.id;
            r.cells = {i.name, i.category, i.location, quantity(q), i.unit,
                       i.minimum ? quantity(i.minimum) : "", number(i.price), number(cost(q, i.price))};
            if (is_low) r.color = RED;
            rows.push_back(r);
        }
        table->set(rows);
        redraw();
    }
    void edit(int id) {
        Item *i = db.item(id);
        if (!i) return;
        editing = id;
        name->value(i->name.c_str());
        category->value(i->category.c_str());
        location->value(i->location.c_str());
        shown_qty = quantity(db.stock()[i->name], FOR_EDIT);
        qty->value(shown_qty.c_str());
        unit->value(i->unit.c_str());
        minimum->value(quantity(i->minimum, FOR_EDIT).c_str());
        price->value(number(i->price, FOR_EDIT).c_str());
        code->value(i->code.c_str());
        note->value(i->note.c_str());
        update_button->activate();
        redraw();
    }
    void reload() { if (editing) edit(editing); }      // the stock may have changed
    void clear_form() {
        editing = 0;
        for (auto i : {name, qty, minimum, price, code, note}) i->value("");
        category->value("");
        location->value("");
        unit->value(T("pcs"));
        update_button->deactivate();
        table->unselect();
        redraw();
    }
    Item chosen() {
        Item *i = editing ? db.item(editing) : nullptr;
        if (!i) throw Error(T("Select an item first."));
        return *i;
    }
    // Adds a new item, or changes the selected one. A changed quantity is
    // saved as a stock count of today.
    void save(bool update) {
        Item i;
        if (update) i = chosen();
        string old = i.name;
        i.name = trim(name->value());
        if (i.name.empty()) throw Error(T("Enter an item name."));
        if (i.name != old && db.item(i.name)) throw Error(T("That item already exists."));
        i.category = category->get();
        i.location = location->get();
        i.unit = unit->get();
        i.minimum = parse_positive(minimum->value());
        i.price = parse_positive(price->value());
        i.code = trim(code->value());
        i.note = trim(note->value());
        Number before = update ? db.stock()[old] : 0, q = parse_number(qty->value());
        if (update && qty->value() == shown_qty) q = before;      // not edited here
        if (q < 0 && q != before) throw Error(T("The value cannot be negative."));
        bool ok = commit([&] {
            if (update) {
                *db.item(i.id) = i;
                for (auto &m : db.moves) if (m.item == old) m.item = i.name;
                if (cur_item == old) cur_item = i.name;
            } else {
                i.id = Store::next_id();
                db.items.push_back(i);
            }
            if (q != before) db.moves.push_back({Store::next_id(), today(), i.name, COUNTED, q, "", ""});
        });
        if (ok) { clear_form(); name->take_focus(); }
    }
    void erase() {
        Item i = chosen();
        auto mine = [&](const Move &m) { return m.item == i.name; };
        auto n = std::count_if(db.moves.begin(), db.moves.end(), mine);
        if (confirm(T("Delete item ") + i.name + T(" and its movements: ") + std::to_string(n) + "?"))
            commit([&] {
                db.moves.erase(std::remove_if(db.moves.begin(), db.moves.end(), mine), db.moves.end());
                db.items.erase(std::find_if(db.items.begin(), db.items.end(),
                                            [&](const Item &x) { return x.id == i.id; }));
            });
    }
    void show_moves() {
        cur_item = chosen().name;
        open_window(MOVES);
    }
};

// ---------------------------------------------------------------- movements
struct Moves : Child {
    Table *table;
    Choice *pick, *type, *item;
    Fl_Input *find, *date, *qty, *who, *note;
    Fl_Button *update_button;
    int editing = 0;
    string shown;

    Moves() : Child("Movements", 900, 500) {
        pick = put(new Choice(75, 36, 230, 24, T("Item:")));
        on(pick, [this] { cur_item = pick->value() > 0 ? pick->get() : ""; refresh(); });
        find = input(375, 36, 170, "Find:");
        find->when(FL_WHEN_CHANGED);
        on(find, [this] { refresh(); });
        table = put(new Table(12, 70, 876, 306,
            {{"Date", 86, FL_ALIGN_LEFT}, {"Item", 200, FL_ALIGN_LEFT}, {"Type", 76, FL_ALIGN_LEFT},
             {"In", 76, FL_ALIGN_RIGHT}, {"Out", 76, FL_ALIGN_RIGHT}, {"Stock", 82, FL_ALIGN_RIGHT},
             {"From / to", 140, FL_ALIGN_LEFT}, {"Note", 130, FL_ALIGN_LEFT}}, 1), GROW_X | GROW_Y);
        table->stripes = true;
        table->click = [this](int r) { edit(table->data[r].id); };
        const int A = FL_ALIGN_TOP_LEFT;
        date = input(12, 402, 96, "Date", MOVE_Y, A);
        type = put(new Choice(116, 402, 110, 24, T("Type")), MOVE_Y);
        item = put(new Choice(234, 402, 300, 24, T("Item")), MOVE_Y | GROW_X);
        for (auto c : {type, item}) c->align(A);
        type->set({T(TYPES[IN]), T(TYPES[OUT]), T(TYPES[COUNTED])});
        qty = input(542, 402, 110, "Quantity", MOVE_Y | MOVE_X, A);
        who = input(660, 402, 228, "From / to", MOVE_Y | MOVE_X, A);
        note = input(12, 454, 482, "Note", MOVE_Y | GROW_X, A);
        for (auto i : {date, qty, who, note}) {
            i->when(FL_WHEN_ENTER_KEY_ALWAYS);
            on(i, [this] { save(editing != 0); });
        }
        button(502, 453, 92, "Add", [this] { save(false); }, MOVE_Y | MOVE_X);
        update_button = button(600, 453, 92, "Update", [this] { save(true); }, MOVE_Y | MOVE_X);
        button(698, 453, 92, "Clear", [this] { clear_form(); }, MOVE_Y | MOVE_X);
        button(796, 453, 92, "Delete", [this] { erase(); }, MOVE_Y | MOVE_X);
        end();
        item->set(item_names());
        clear_form();
    }
    void refresh() override {
        item->set(item_names());
        pick->set(with_all(item_names()));
        if (cur_item.empty()) { pick->value(0); pick->redraw(); }
        else pick->pick(cur_item);
        if ((editing && !db.move(editing)) || shown != cur_item) clear_form();
        shown = cur_item;
        caption = string(T("Movements")) + (cur_item.empty() ? "" : ": " + cur_item);
        Totals stock;
        string needle = plain(trim(find->value()));
        vector<Table::Row> rows;
        for (auto &m : db.moves) {
            Number &s = stock[m.item], before = s;
            m.apply(s);
            if ((!cur_item.empty() && m.item != cur_item) ||
                plain(m.item + "\n" + m.who + "\n" + m.note + "\n" + m.date).find(needle) == string::npos)
                continue;
            Table::Row r;
            r.id = m.id;
            r.cells = {m.date, m.item, T(TYPES[m.type]), s > before ? quantity(s - before) : "",
                       s < before ? quantity(before - s) : "", quantity(s), m.who, m.note};
            if (s < 0) r.color = RED;
            rows.push_back(r);
        }
        table->set(rows, true);
        redraw();
    }
    void edit(int id) {
        Move *m = db.move(id);
        if (!m) return;
        editing = id;
        date->value(m->date.c_str());
        type->pick(T(TYPES[m->type]));
        item->pick(m->item);
        qty->value(quantity(m->qty, FOR_EDIT).c_str());
        who->value(m->who.c_str());
        note->value(m->note.c_str());
        update_button->activate();
        redraw();
    }
    void clear_form() {
        editing = 0;
        for (auto i : {qty, who, note}) i->value("");
        date->value(today().c_str());
        if (!cur_item.empty()) item->pick(cur_item);
        update_button->deactivate();
        table->unselect();
        redraw();
    }
    void save(bool update) {
        if (db.items.empty()) throw Error(T("Add an item first, in the Items window."));
        Move m;
        if (update) m = chosen();
        m.date = past_date(date->value());
        m.type = std::max(0, type->value());
        m.item = item->get();
        if (trim(qty->value()).empty()) throw Error(T("Enter a quantity greater than zero."));
        m.qty = parse_positive(qty->value());
        if (!m.qty && m.type != COUNTED) throw Error(T("Enter a quantity greater than zero."));
        m.who = trim(who->value());
        m.note = trim(note->value());
        if (!update) m.id = Store::next_id();
        bool ok = commit_moves([&](Store &s) {
            if (update) *s.move(m.id) = m;
            else s.moves.push_back(m);
        });
        if (ok) { clear_form(); qty->take_focus(); }
    }
    Move chosen() {
        Move *m = editing ? db.move(editing) : nullptr;
        if (!m) throw Error(T("Select a movement first."));
        return *m;
    }
    void erase() {
        Move m = chosen();
        if (confirm(T("Delete movement: ") + m.date + " " + m.item + " " + quantity(m.qty) + "?"))
            commit_moves([&](Store &s) {
                s.moves.erase(std::find_if(s.moves.begin(), s.moves.end(),
                                           [&](const Move &x) { return x.id == m.id; }));
            });
    }
};

// ------------------------------------------------------------- file dialogs
static string choose_file(const char *title, const char *pattern, const string &start) {
    typedef Fl_File_Chooser C;
    fl_ok = "OK";
    fl_cancel = T("Cancel");
    C::show_label = T("Show:");
    C::favorites_label = T("Favorites");
    C::add_favorites_label = T("Add to Favorites");
    C::manage_favorites_label = T("Manage Favorites");
    C::filename_label = T("Filename:");
    C::preview_label = T("Preview");
    C::hidden_label = T("Show hidden files");
    C::new_directory_label = T("New Directory?");
    C::new_directory_tooltip = T("Create a new directory.");
    C::filesystems_label = T("My Computer");
    C::all_files_label = T("All Files (*)");
    C::custom_filter_label = T("Custom Filter");
    C c(start.c_str(), pattern, C::CREATE, title);
    c.ok_label("OK");
    c.show();
    while (c.shown()) Fl::wait();
    return c.count() && c.value() ? c.value() : "";
}

static string ask_file(const char *title, const string &suggest) {
    string f = choose_file(title, "*", suggest);
    if (f.empty()) return "";
    string p = fs::weakly_canonical(fs::absolute(f)).string();
    if (p == db.path) throw Error(T("That is your data file. Choose another name."));
    if (fs::exists(p) && !confirm(T("Replace ") + p + "?")) return "";
    return p;
}
static void write_text(const string &path, const string &text) {
    std::ofstream o(path);
    o << text;
    o.close();
    if (!o) throw Error(T("Could not write ") + path);
}
// Pads by characters, not bytes, so columns stay straight in every language.
static string pad(const string &s, int width, bool right = false) {
    int n = std::max(0, width - fl_utf_nb_char((const unsigned char *)s.c_str(), (int)s.size()));
    return right ? string(n, ' ') + s : s + string(n, ' ');
}

// ------------------------------------------------------- import and export
struct CsvRow { int line; vector<string> cells; };

// Reads comma, semicolon or tab separated text; the first line decides which.
static vector<CsvRow> parse_csv(string text) {
    if (text.compare(0, 3, "\xEF\xBB\xBF") == 0) text.erase(0, 3);
    if (!text.empty() && !fl_utf8test(text.c_str(), (unsigned)text.size()))
        throw Error(T("The file is not in UTF-8. Save it again as \"CSV UTF-8\"."));
    char sep = ',';
    string first = text.substr(0, text.find('\n'));
    for (char c : {';', '\t'})
        if (std::count(first.begin(), first.end(), c) > std::count(first.begin(), first.end(), sep)) sep = c;
    vector<CsvRow> rows;
    CsvRow row{1, {""}};
    int line = 1;
    bool quoted = false;
    auto finish = [&] {
        for (auto &c : row.cells) c = trim(c);
        if (row.cells.size() > 1 || !row.cells[0].empty()) rows.push_back(row);
    };
    for (size_t i = 0; i < text.size(); i++) {
        char c = text[i];
        if (c == '\n') line++;
        if (quoted) {
            if (c != '"') row.cells.back() += c;
            else if (i + 1 < text.size() && text[i + 1] == '"') { row.cells.back() += c; i++; }
            else quoted = false;
        } else if (c == '"' && trim(row.cells.back()).empty()) { row.cells.back().clear(); quoted = true; }
        else if (c == sep) row.cells.push_back("");
        else if (c == '\n') { finish(); row = {line, {""}}; }
        else if (c != '\r') row.cells.back() += c;
    }
    if (quoted) throw Error(T("Line ") + std::to_string(row.line) + T(": a quote is not closed"));
    finish();
    return rows;
}

// Excel expects semicolons where the decimal sign is a comma.
static string csv_line(const vector<string> &cells) {
    const char sep = lang == EN ? ',' : ';';
    string s;
    for (auto &c : cells) {
        if (&c != &cells[0]) s += sep;
        if (c.find_first_of(string("\"\r\n") + sep) == string::npos) { s += c; continue; }
        s += '"';
        for (char x : c) s += x == '"' ? "\"\"" : string(1, x);
        s += '"';
    }
    return s + "\r\n";
}
static void write_csv(const char *title, const char *file, const vector<const char *> &head,
                      const vector<vector<string>> &rows) {
    string p = ask_file(title, fs::path(db.path).parent_path() / file);
    if (p.empty()) return;
    vector<string> h;
    for (auto t : head) h.push_back(T(t));
    string s = "\xEF\xBB\xBF" + csv_line(h);       // the mark tells Excel that this is UTF-8
    for (auto &r : rows) s += csv_line(r);
    write_text(p, s);
}
static void export_items() {
    Totals stock = db.stock();
    vector<vector<string>> rows;
    for (auto &i : db.items)
        rows.push_back({i.name, i.category, i.location, quantity(stock[i.name], FOR_EDIT), i.unit,
                        quantity(i.minimum, FOR_EDIT), number(i.price, FOR_EDIT),
                        number(cost(stock[i.name], i.price), FOR_EDIT), i.code, i.note});
    write_csv(T("Export items"), "pohreb-items.csv",
              {"Item", "Category", "Location", "Quantity", "Unit", "Minimum", "Price", "Value", "Code", "Note"}, rows);
}
static void export_moves() {
    vector<vector<string>> rows;
    for (auto &m : db.moves)
        rows.push_back({m.date, m.item, T(TYPES[m.type]), quantity(m.qty, FOR_EDIT), m.who, m.note});
    write_csv(T("Export movements"), "pohreb-movements.csv",
              {"Date", "Item", "Type", "Quantity", "From / to", "Note"}, rows);
}

// True if the text is this word in any of the three languages.
static bool means(const string &text, const char *en) {
    string s = plain(text);
    for (auto &t : TEXTS)
        if (!strcmp(t.en, en)) return s == plain(t.en) || s == plain(t.ro) || s == plain(t.ru);
    return false;
}
static bool confirm_import(size_t added, size_t changed, size_t same) {
    if (added + changed == 0) {
        fl_close = T("Close");
        fl_message("%s", T("Nothing to import: everything in this file is already here."));
        return false;
    }
    return confirm(T("New: ") + std::to_string(added) + T("     Changed: ") + std::to_string(changed) +
                   T("     Same: ") + std::to_string(same) + "\n\n" + T("Import this file?"));
}

typedef std::map<string, string> Cells;      // English column title -> text; only columns in the file
static bool has(const Cells &c, const char *column) { return c.count(column) > 0; }

// New names become new items. For known names, the columns in the file replace
// the old values, and a different quantity is saved as a stock count of today.
static void import_items(const vector<std::pair<int, Cells>> &rows) {
    struct Change { Item item; bool added, set; Number qty; };
    vector<Change> changes;
    std::set<string> seen;
    Totals stock = db.stock();
    size_t added = 0, same = 0;
    for (auto &row : rows) {
        const Cells &c = row.second;
        try {
            string name = c.at("Item");
            if (name.empty()) throw Error(T("Enter an item name."));
            if (!seen.insert(name).second) throw Error(T("duplicate item"));
            Item *known = db.item(name), i;
            if (known) i = *known;
            else { i.name = name; i.unit = T("pcs"); }
            for (auto f : {std::make_pair("Category", &Item::category), std::make_pair("Location", &Item::location),
                           std::make_pair("Unit", &Item::unit), std::make_pair("Code", &Item::code),
                           std::make_pair("Note", &Item::note)})
                if (has(c, f.first)) i.*f.second = c.at(f.first);
            if (has(c, "Minimum")) i.minimum = parse_positive(c.at("Minimum"));
            if (has(c, "Price")) i.price = parse_positive(c.at("Price"));
            Number before = known ? stock[name] : 0, q = before;
            if (has(c, "Quantity") && !c.at("Quantity").empty()) q = parse_number(c.at("Quantity"));
            if (q < 0 && q != before) throw Error(T("The value cannot be negative."));
            auto fields = [](const Item &x) {
                return std::tie(x.category, x.location, x.unit, x.code, x.note, x.minimum, x.price);
            };
            if (known && q == before && fields(i) == fields(*known)) { same++; continue; }
            if (!known) added++;
            changes.push_back({i, !known, q != before, q});
        } catch (const Error &e) {
            throw Error(T("Line ") + std::to_string(row.first) + ": " + e.what());
        }
    }
    if (!confirm_import(added, changes.size() - added, same)) return;
    bool ok = commit([&] {
        for (auto &c : changes) {
            if (c.added) {
                c.item.id = Store::next_id();
                db.items.push_back(c.item);
            } else *db.item(c.item.id) = c.item;
            if (c.set) db.moves.push_back({Store::next_id(), today(), c.item.name, COUNTED, c.qty, "", ""});
        }
    });
    if (ok && wins[ITEMS]) static_cast<Items *>(wins[ITEMS])->clear_form();
}

// Movements that are already here are skipped, so a file can be imported twice.
static void import_moves(const vector<std::pair<int, Cells>> &rows) {
    vector<Move> added;
    std::set<int> used;
    size_t same = 0;
    for (auto &row : rows) {
        const Cells &c = row.second;
        auto cell = [&](const char *column) { return has(c, column) ? c.at(column) : string(); };
        try {
            Move m;
            m.date = past_date(cell("Date"));
            m.item = cell("Item");
            if (!db.item(m.item)) throw Error(T("unknown item: ") + m.item);
            for (m.type = IN; m.type <= COUNTED && !means(cell("Type"), TYPES[m.type]);) m.type++;
            if (m.type > COUNTED) throw Error(T("type must be in, out or count"));
            m.qty = parse_positive(cell("Quantity"));
            if (cell("Quantity").empty() || (!m.qty && m.type != COUNTED))
                throw Error(T("Enter a quantity greater than zero."));
            m.who = cell("From / to");
            m.note = cell("Note");
            auto old = std::find_if(db.moves.begin(), db.moves.end(), [&](const Move &x) {
                return !used.count(x.id) && std::tie(x.date, x.item, x.type, x.qty, x.who, x.note) ==
                                            std::tie(m.date, m.item, m.type, m.qty, m.who, m.note);
            });
            if (old != db.moves.end()) { used.insert(old->id); same++; continue; }
            m.id = Store::next_id();
            added.push_back(m);
        } catch (const Error &e) {
            throw Error(T("Line ") + std::to_string(row.first) + ": " + e.what());
        }
    }
    if (!confirm_import(added.size(), 0, same)) return;
    commit_moves([&](Store &s) { s.moves.insert(s.moves.end(), added.begin(), added.end()); });
}

// The column titles decide whether the file holds items or movements.
static void import_file() {
    string p = choose_file(T("Import a CSV file"), "*.csv", fs::path(db.path).parent_path().string() + "/");
    if (p.empty()) return;
    std::ifstream in(p, std::ios::binary);
    std::ostringstream text;
    if (!in || !fs::is_regular_file(p)) throw Error(T("Cannot read ") + p);
    text << in.rdbuf();
    vector<CsvRow> csv = parse_csv(text.str());
    vector<const char *> columns;
    Cells found;
    if (!csv.empty())
        for (auto &title : csv[0].cells) {
            const char *match = nullptr;
            for (const char *c : {"Item", "Category", "Location", "Quantity", "Unit", "Minimum", "Price", "Code",
                                  "Note", "Date", "Type", "From / to"})
                if (means(title, c)) match = c;
            if (means(title, "Name")) match = "Item";
            if (match && !found.emplace(match, "").second) throw Error(T("This column appears twice: ") + title);
            columns.push_back(match);
        }
    if (!has(found, "Item"))
        throw Error(T("The first line must have column titles, with at least \"Item\"."));
    vector<std::pair<int, Cells>> rows;
    for (size_t r = 1; r < csv.size(); r++) {
        Cells c = found;
        bool empty = true;
        for (size_t i = 0; i < columns.size() && i < csv[r].cells.size(); i++) {
            if (columns[i]) c[columns[i]] = csv[r].cells[i];
            if (!csv[r].cells[i].empty()) empty = false;
        }
        if (!empty) rows.push_back({csv[r].line, c});
    }
    if (has(found, "Date") && has(found, "Type")) import_moves(rows);
    else import_items(rows);
}

// ------------------------------------------------------------------- to buy
struct Buy : Child {
    Table *table;
    Fl_Box *head;

    Buy() : Child("To buy", 780, 420) {
        head = text(12, 34, 370, 28, "", GROW_X, FL_ALIGN_LEFT, true);
        button(446, 35, 136, "Goods in...", [this] {
            Item *i = table->selected < 0 ? nullptr : db.item(table->data[table->selected].id);
            if (!i) throw Error(T("Select an item first."));
            ask_move(*i, IN, i->minimum - db.stock()[i->name]);
        }, MOVE_X);
        button(588, 35, 180, "Save as text...", [this] {
            string p = ask_file(T("Save the list"), fs::path(db.path).parent_path() / "pohreb-list.txt");
            if (!p.empty()) write_text(p, list());
        }, MOVE_X);
        table = put(new Table(12, 70, 756, 336,
            {{"Item", 220, FL_ALIGN_LEFT}, {"Location", 130, FL_ALIGN_LEFT}, {"Stock", 80, FL_ALIGN_RIGHT},
             {"Minimum", 80, FL_ALIGN_RIGHT}, {"To buy", 100, FL_ALIGN_RIGHT}, {"Unit", 60, FL_ALIGN_LEFT},
             {"Cost", 100, FL_ALIGN_RIGHT}}, 0), GROW_X | GROW_Y);
        table->stripes = true;
        end();
    }
    void refresh() override {
        Totals stock = db.stock();
        vector<Table::Row> rows;
        Number total = 0;
        for (auto &i : db.items) {
            Number q = stock[i.name], need = i.minimum - q;
            if (need <= 0) continue;
            total += cost(need, i.price);
            Table::Row r;
            r.id = i.id;
            r.cells = {i.name, i.location, quantity(q), quantity(i.minimum), quantity(need), i.unit,
                       number(cost(need, i.price))};
            rows.push_back(r);
        }
        table->set(rows);
        head->copy_label((T("Items to buy: ") + std::to_string(rows.size()) + T("     Cost: ") + number(total)).c_str());
        redraw();
    }
    string list() {
        string s = string(T("TO BUY")) + "  " + today() + "\n\n";
        for (auto &r : table->data)
            s += "[ ] " + pad(r.cells[0], 36) + pad(r.cells[4], 10, true) + " " + r.cells[5] + "\n";
        return s;
    }
};

// -------------------------------------------------------------- stock count
// Item id -> counted quantity, until Finish. Kept outside the window, because
// changing the language builds the window again.
static std::map<int, Number> counted;

struct Count : Child {
    Table *table;
    Choice *by_location;
    Fl_Input *found;
    Fl_Box *info;

    Count() : Child("Stock count", 780, 470) {
        by_location = put(new Choice(85, 36, 170, 24, T("Location:")));
        on(by_location, [this] { table->unselect(); refresh(); });
        text(12, 66, 700, 22, "Click an item, type what you counted, then press Enter:", GROW_X);
        table = put(new Table(12, 92, 756, 322,
            {{"Item", 220, FL_ALIGN_LEFT}, {"Location", 140, FL_ALIGN_LEFT}, {"Expected", 90, FL_ALIGN_RIGHT},
             {"Counted", 90, FL_ALIGN_RIGHT}, {"Difference", 90, FL_ALIGN_RIGHT}, {"Unit", 60, FL_ALIGN_LEFT}}, 0),
            GROW_X | GROW_Y);
        table->stripes = true;
        table->click = table->twice = [this](int r) { go(r); };
        found = input(90, 429, 100, "Counted", MOVE_Y);
        found->when(FL_WHEN_ENTER_KEY_ALWAYS);
        on(found, [this] { set_count(); });
        button(198, 428, 92, "Set", [this] { set_count(); }, MOVE_Y);
        button(652, 428, 116, "Finish", [this] { finish(); }, MOVE_Y | MOVE_X);
        info = text(300, 428, 344, 26, "", MOVE_Y | GROW_X, FL_ALIGN_CENTER, true);
        end();
    }
    void refresh() override {
        by_location->set(with_all(values_of(&Item::location)));
        Totals stock = db.stock();
        vector<Table::Row> rows;
        int different = 0;
        for (auto it = counted.begin(); it != counted.end();) {
            Item *i = db.item(it->first);
            if (!i) { it = counted.erase(it); continue; }
            if (stock[i->name] != it->second) different++;
            ++it;
        }
        for (auto &i : db.items) {
            if (by_location->value() > 0 && i.location != by_location->get()) continue;
            Number q = stock[i.name];
            Table::Row r;
            r.id = i.id;
            auto c = counted.find(i.id);
            bool done = c != counted.end();
            r.cells = {i.name, i.location, quantity(q), done ? quantity(c->second) : "",
                       done ? quantity(c->second - q) : "", i.unit};
            if (done) r.color = c->second == q ? GREEN : RED;
            rows.push_back(r);
        }
        table->set(rows);
        info->copy_label((T("Counted so far: ") + std::to_string(counted.size()) +
                          T("     Different: ") + std::to_string(different)).c_str());
        redraw();
    }
    void go(int row) {
        table->select(row);
        auto c = counted.find(table->data[row].id);
        found->value(c == counted.end() ? "" : quantity(c->second, FOR_EDIT).c_str());
        found->take_focus();
    }
    void set_count() {
        int row = table->selected;
        if (row < 0) throw Error(T("Select an item first."));
        if (trim(found->value()).empty()) throw Error(T("Type the counted quantity."));
        counted[table->data[row].id] = parse_positive(found->value());
        found->value("");
        refresh();
        if (row + 1 < (int)table->data.size()) go(row + 1);
    }
    void finish() {
        if (counted.empty()) throw Error(T("Nothing has been counted yet."));
        if (!confirm(T("Save the counted quantities?"))) return;
        Totals stock = db.stock();
        bool ok = commit([&] {
            for (auto &c : counted) {
                Item *i = db.item(c.first);
                if (i && stock[i->name] != c.second)
                    db.moves.push_back({Store::next_id(), today(), i->name, COUNTED, c.second, "", ""});
            }
        });
        if (ok) { counted.clear(); found->value(""); table->unselect(); refresh(); }
    }
};

// --------------------------------------------------------- report and graph
static vector<std::pair<string, Number>> value_by(string Item::*field) {
    Totals stock = db.stock(), t;
    for (auto &i : db.items) t[(i.*field).empty() ? T("(not set)") : i.*field] += cost(stock[i.name], i.price);
    vector<std::pair<string, Number>> v(t.begin(), t.end());
    std::stable_sort(v.begin(), v.end(), [](auto &a, auto &b) { return a.second > b.second; });
    return v;
}

struct Report : Child {
    Fl_Text_Buffer *buf = new Fl_Text_Buffer;
    Fl_Text_Display *view;
    ~Report() { view->buffer(nullptr); delete buf; }

    Report() : Child("Stock value", 560, 480) {
        button(12, 35, 180, "Save as text...", [this] {
            string p = ask_file(T("Save report"), fs::path(db.path).parent_path() / "pohreb-report.txt");
            char *t = buf->text();
            string s = t;
            free(t);
            if (!p.empty()) write_text(p, s);
        });
        view = put(new Fl_Text_Display(12, 72, 536, 392), GROW_X | GROW_Y);
        view->buffer(buf);
        view->textfont(FL_COURIER);
        end();
    }
    void refresh() override {
        string s = string(T("STOCK VALUE")) + "  " + today() + "\n";
        auto line = [&](const string &n, Number v) { s += "  " + pad(n, 32) + pad(number(v), 14, true) + "\n"; };
        for (auto field : {&Item::category, &Item::location}) {
            s += string("\n") + T(field == &Item::category ? "BY CATEGORY" : "BY LOCATION") + "\n";
            Number total = 0;
            for (auto &x : value_by(field)) { line(x.first, x.second); total += x.second; }
            s += "  " + string(46, '-') + "\n";
            line(T("Total"), total);
        }
        buf->text(s.c_str());
        redraw();
    }
};

struct Bars : Fl_Widget {
    string Item::*field = &Item::category;
    Bars(int x, int y, int w, int h) : Fl_Widget(x, y, w, h) {}
    void draw() override {
        fl_draw_box(FL_DOWN_BOX, x(), y(), w(), h(), FL_WHITE);
        auto v = value_by(field);
        const size_t most = 10;
        if (v.size() > most) {
            Number rest = 0;
            for (size_t i = most - 1; i < v.size(); i++) rest += v[i].second;
            v.resize(most - 1);
            v.push_back({T("(others)"), rest});
        }
        Number top = 1;
        for (auto &x : v) top = std::max(top, x.second);
        int left = x() + 160, room = w() - 160 - 110, step = std::min(38, (h() - 24) / std::max(1, (int)v.size()));
        fl_font(FL_HELVETICA, FL_NORMAL_SIZE);
        for (size_t i = 0; i < v.size(); i++) {
            int Y = y() + 12 + (int)i * step, len = int(room * (double)std::max(Number(0), v[i].second) / top);
            fl_color(FL_BLACK);
            fl_draw(v[i].first.c_str(), x() + 8, Y, 144, step, FL_ALIGN_RIGHT | FL_ALIGN_CLIP, nullptr, 0);
            if (len > 0) fl_draw_box(FL_BORDER_BOX, left, Y + step / 6, std::max(2, len), step * 2 / 3, look().accent);
            fl_color(FL_BLACK);
            fl_draw(number(v[i].second).c_str(), left + len + 8, Y, 110, step, FL_ALIGN_LEFT);
        }
    }
};

struct Graph : Child {
    Graph() : Child("Graph", 700, 430) {
        auto by = put(new Choice(12, 36, 160, 24));
        by->set({T("Category"), T("Location")});
        auto bars = put(new Bars(12, 72, 676, 342), GROW_X | GROW_Y);
        on(by, [bars, by] { bars->field = by->value() == 1 ? &Item::location : &Item::category; bars->redraw(); });
        end();
    }
    void refresh() override { redraw(); }
};

// -------------------------------------------------------------- main window
struct Desk : Fl_Window {
    Desk(int x, int y, int w, int h) : Fl_Window(x, y, w, h) {
        box(FL_FLAT_BOX);
        end();
        resizable(nullptr);
    }
    void draw() override {
        if (look_id == MAC7)                 // grey made of black and white dots
            fl_draw_image([](void *, int x, int y, int w, uchar *p) {
                for (int i = 0; i < w; i++) p[i] = (x + i + y) % 2 ? 255 : 90;
            }, nullptr, 0, 0, w(), h(), 1);
        else { fl_color(look().desktop); fl_rectf(0, 0, w(), h()); }
        draw_children();
    }
    void resize(int x, int y, int w, int h) override {
        Fl_Window::resize(x, y, w, h);
        for (auto c : wins)
            if (c && c->maximized) c->resize(0, 0, std::max(c->w0, w), std::max(c->h0, h));
        layout_icons();
    }
};

static void open_window(int which) {
    Child *&c = wins[which];
    if (!c) {
        Fl_Group::current(nullptr);
        switch (which) {
            case ITEMS: c = new Items; break;
            case MOVES: c = new Moves; break;
            case BUY: c = new Buy; break;
            case COUNT: c = new Count; break;
            case REPORT: c = new Report; break;
            default: c = new Graph;
        }
        c->which = which;
        desk->add(c);
        c->position(std::max(0, std::min(16 + 24 * which, desk->w() - c->w())),
                    std::max(0, std::min(12 + 22 * which, desk->h() - c->h())));
    }
    c->minimized = false;
    layout_icons();
    c->refresh();
    c->show();
    bring_to_front(c);
    c->take_focus();
}

static void refresh_all() {
    if (!db.item(cur_item)) cur_item.clear();
    root->copy_label(("Pohreb - " + fs::path(db.path).filename().string()).c_str());
    Totals stock = db.stock();
    Number value = 0;
    int low = 0;
    for (auto &i : db.items) {
        value += cost(stock[i.name], i.price);
        if (stock[i.name] < i.minimum) low++;
    }
    status->copy_label(lbl(T("Items: ") + std::to_string(db.items.size()) + T("     Value: ") + number(value) +
                           T("     To buy: ") + std::to_string(low) + T("     File: ") + db.path).c_str());
    for (auto c : wins) if (c && c->shown()) c->refresh();
}

// Toolbar icons, 32 x 28 pixels: a few solid shapes with a black outline.
static void paint_icon(int icon, int X, int Y) {
    auto shape = [&](std::initializer_list<int> p, Fl_Color c) {
        for (bool fill : {true, false}) {
            fl_color(fill ? c : FL_BLACK);
            if (fill) fl_begin_polygon(); else fl_begin_loop();
            for (auto q = p.begin(); q != p.end(); q += 2) fl_vertex(X + q[0], Y + q[1]);
            if (fill) fl_end_polygon(); else fl_end_loop();
        }
    };
    auto box = [&](int x, int y, int w, int h, Fl_Color c) { fl_draw_box(FL_BORDER_BOX, X + x, Y + y, w, h, c); };
    auto line = [&](std::initializer_list<int> p, Fl_Color c, int width) {
        fl_color(c);
        fl_line_style(FL_SOLID, width);
        for (auto q = p.begin(); q + 2 != p.end(); q += 2) fl_line(X + q[0], Y + q[1], X + q[2], Y + q[3]);
        fl_line_style(0);
    };
    const Fl_Color gold = fl_rgb_color(255, 208, 64), blue = fl_rgb_color(64, 128, 208),
                   sand = fl_rgb_color(240, 200, 140), tan = fl_rgb_color(212, 160, 96),
                   wood = fl_rgb_color(176, 112, 48);
    switch (icon) {
        case ITEMS:       // box
            shape({16, 0, 30, 6, 16, 12, 2, 6}, sand);
            shape({2, 6, 16, 12, 16, 27, 2, 21}, tan);
            shape({30, 6, 16, 12, 16, 27, 30, 21}, wood);
            break;
        case MOVES:       // arrow in, arrow out
            shape({2, 5, 18, 5, 18, 1, 29, 7, 18, 13, 18, 9, 2, 9}, GREEN);
            shape({29, 18, 13, 18, 13, 14, 2, 20, 13, 26, 13, 22, 29, 22}, RED);
            break;
        case BUY:         // cart
            line({1, 3, 6, 3, 11, 21, 27, 21}, FL_BLACK, 2);
            shape({7, 6, 30, 6, 26, 17, 10, 17}, blue);
            fl_color(FL_BLACK);
            fl_pie(X + 10, Y + 22, 6, 6, 0, 360);
            fl_pie(X + 22, Y + 22, 6, 6, 0, 360);
            break;
        case COUNT:       // checked sheet on a clipboard
            box(5, 2, 22, 26, wood);
            box(8, 6, 16, 19, FL_WHITE);
            box(11, 0, 10, 5, gold);
            line({11, 15, 15, 20, 21, 10}, GREEN, 3);
            break;
        case REPORT:      // page
            box(6, 0, 20, 28, FL_WHITE);
            for (int y : {7, 14, 21}) line({10, y, 22, y}, FL_BLACK, 2);
            break;
        case GRAPH:       // bars
            box(3, 14, 8, 13, GREEN);
            box(12, 2, 8, 25, ACCENT);
            box(21, 8, 8, 19, gold);
            break;
    }
}

// Changes the drawn icon into the style of the look: softer colours with a
// shadow, four shades of grey, or only black and white dots.
static void draw_icon(int icon, int X, int Y) {
    const int style = look().icons, W = 36, H = 31;
    if (style == ICON_COLOR) return paint_icon(icon, X, Y);
    static Fl_RGB_Image *made[4][NWIN];
    Fl_RGB_Image *&image = made[style][icon];
    if (!image) {
        vector<uchar> in(W * H * 3);
        auto *out = new uchar[W * H * 4]();           // kept as long as the program runs
        const Fl_Color key = fl_rgb_color(255, 0, 255);
        Fl_Offscreen page = fl_create_offscreen(W, H);
        fl_begin_offscreen(page);
        fl_color(key);
        fl_rectf(0, 0, W, H);
        paint_icon(icon, 0, 0);
        fl_read_image(in.data(), 0, 0, W, H);
        fl_end_offscreen();
        fl_delete_offscreen(page);
        auto solid = [&](int x, int y) {
            const uchar *p = &in[(y * W + x) * 3];
            return x >= 0 && y >= 0 && !(p[0] == 255 && p[1] == 0 && p[2] == 255);
        };
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                const uchar *p = &in[(y * W + x) * 3];
                uchar *q = out + (y * W + x) * 4;
                if (!solid(x, y)) {
                    if (style == ICON_SOFT && x > 1 && y > 1 && solid(x - 2, y - 2)) q[3] = 70;      // shadow
                    continue;
                }
                q[3] = 255;
                int light = (p[0] * 30 + p[1] * 59 + p[2] * 11) / 100;
                if (style == ICON_GREY) q[0] = q[1] = q[2] = uchar((light + 42) / 85 * 85);
                else if (style == ICON_MONO) q[0] = q[1] = q[2] = light > 185 || (light > 100 && (x + y) % 2) ? 255 : 0;
                else for (int i = 0; i < 3; i++)      // light from above, and no hard black
                    q[i] = uchar(light < 8 ? 60 + 12 * i : p[i] + (255 - p[i]) * (H - y) / (H * 2));
            }
        image = new Fl_RGB_Image(out, W, H, 4);
    }
    image->draw(X, Y);
}

// A minimized window: an icon at the bottom of the desktop. Double click opens it.
struct MinIcon : Fl_Widget {
    int which;
    MinIcon(int which) : Fl_Widget(0, 0, 96, 84), which(which) {}
    void draw() override {
        bool sel = Fl::focus() == this;
        if (look_id == NEXT || look_id == CDE) fl_draw_box(FL_UP_BOX, x() + 20, y() - 4, 56, 38, FL_GRAY);
        draw_icon(which, x() + 32, y() + 2);
        fl_font(FL_HELVETICA, 12);
        string t = wins[which] ? wins[which]->caption : "";
        int tw = 90, th = 0;
        fl_measure(t.c_str(), tw, th, 0);
        th = std::min(th, 46);
        fl_color(sel ? look().accent : FL_WHITE);
        fl_rectf(x() + (w() - tw) / 2 - 3, y() + 34, tw + 6, th + 2);
        fl_color(sel ? FL_WHITE : FL_BLACK);
        fl_draw(t.c_str(), x() + (w() - tw) / 2, y() + 35, tw + 1, th,
                FL_ALIGN_CENTER | FL_ALIGN_WRAP | FL_ALIGN_CLIP, nullptr, 0);
    }
    int handle(int e) override {
        if (e == FL_FOCUS || e == FL_UNFOCUS) { desk->redraw(); return 1; }
        if (e == FL_PUSH) {
            Fl::focus(this);
            desk->redraw();
            if (Fl::event_clicks()) { Fl::event_clicks(0); open_window(which); }
            return 1;
        }
        if (e == FL_KEYBOARD && Fl::event_key() == FL_Enter) { open_window(which); return 1; }
        return Fl_Widget::handle(e);
    }
};

static void layout_icons() {
    static MinIcon *icons[NWIN];
    int X = 6, Y = desk->h() - 88;
    for (int i = 0; i < NWIN; i++) {
        bool on = wins[i] && wins[i]->minimized;
        if (!icons[i]) {
            if (!on) continue;
            Fl_Group::current(nullptr);
            icons[i] = new MinIcon(i);
            desk->add(icons[i]);
        }
        if (!on) { icons[i]->hide(); continue; }
        icons[i]->position(X, Y);
        icons[i]->show();
        X += 100;
        if (X + 96 > desk->w()) { X = 6; Y -= 88; }
    }
    desk->redraw();
}

static void activate_next() {
    active_child = nullptr;
    for (auto c : wins)
        if (c && c->shown()) return bring_to_front(c);
}

struct ToolButton : Fl_Button {
    int icon;
    ToolButton(int x, int y, int icon, const char *t) : Fl_Button(x, y, 76, 54, t), icon(icon) {
        on(this, [icon] { open_window(icon); });
        clear_visible_focus();
    }
    void draw() override {
        if (value()) draw_box(FL_DOWN_BOX, FL_GRAY);
        else if (!look().flat_tools || Fl::belowmouse() == this) draw_box(FL_UP_BOX, FL_GRAY);
        else draw_box(FL_FLAT_BOX, FL_GRAY);
        int o = value() ? 1 : 0, X = x() + 22 + o, Y = y() + 5 + o;
        draw_icon(icon, X, Y);
        fl_font(FL_HELVETICA, 12);
        fl_color(FL_BLACK);
        fl_draw(label(), x() + o, y() + 35 + o, w(), 16, FL_ALIGN_CENTER);
    }
    int handle(int e) override {
        if (e == FL_ENTER || e == FL_LEAVE) redraw();      // flat buttons rise under the mouse
        return Fl_Button::handle(e);
    }
};

static void switch_to(const string &path) {
    db = Store::open(path);      // throws before anything is replaced
    refresh_all();
}

static void change_language(int l);
static void change_look(int l);

static void run_menu(Fl_Widget *, void *p) {
    long n = (long)p;
    if (n < NWIN) return open_window((int)n);
    try {
        if (n == 100) {
            string f = choose_file(T("Open a data file, or type a new name"), "*.txt", db.path);
            if (!f.empty()) switch_to(f);
        } else if (n == 101) {
            if (!fs::exists(db.path)) throw Error(T("The data file no longer exists."));
            switch_to(db.path);
        } else if (n == 102) {
            string p = ask_file(T("Save a backup copy"),
                                fs::path(db.path).parent_path() / ("pohreb-" + today() + ".txt"));
            if (!p.empty()) fs::copy_file(db.path, p, fs::copy_options::overwrite_existing);
        } else if (n == 103) {
            root->hide();
        } else if (n == 104) {
            import_file();
        } else if (n == 105) {
            export_items();
        } else if (n == 106) {
            export_moves();
        } else if (n >= 140) {
            change_look((int)n - 140);
        } else if (n >= 130) {
            change_language((int)n - 130);
        } else if (n == 110) {
            int i = 0;
            for (auto c : wins)
                if (c && c->shown()) {
                    if (c->maximized) c->maximize();
                    c->position(16 + 28 * i, 12 + 28 * i);
                    i++;
                    bring_to_front(c);
                }
        } else if (n == 111) {
            for (auto c : wins) if (c) { c->hide(); c->minimized = false; }
            active_child = nullptr;
            layout_icons();
        } else if (n == 120) {
            fl_close = T("Close");
            fl_message("%s", lbl(string("Pohreb\n") + T("Inventory manager") + "\n\n" + T("Author: ") + "Arvat Vladimir\n\n" + T("Data file: ") + "\n" + db.path).c_str());
        }
    } catch (const std::exception &e) { error(e.what()); }
}

#define CMD(n) run_menu, (void *)(long)(n)
static Fl_Menu_Item MENU[] = {
    {"&File", 0, 0, 0, FL_SUBMENU},
        {"&New or open...", FL_CTRL + 'o', CMD(100)},
        {"&Reload from disk", 0, CMD(101)},
        {"&Backup copy...", 0, CMD(102), FL_MENU_DIVIDER},
        {"&Import...", 0, CMD(104)},
        {"Export i&tems...", 0, CMD(105)},
        {"Export mo&vements...", 0, CMD(106), FL_MENU_DIVIDER},
        {"E&xit", FL_CTRL + 'q', CMD(103)}, {0},
    {"&Stock", 0, 0, 0, FL_SUBMENU},
        {"&Items", FL_CTRL + 'i', CMD(ITEMS)},
        {"&Movements", FL_CTRL + 'm', CMD(MOVES)},
        {"&To buy", FL_CTRL + 'b', CMD(BUY)},
        {"Stock &count", FL_CTRL + 'k', CMD(COUNT)}, {0},
    {"&Reports", 0, 0, 0, FL_SUBMENU},
        {"&Stock value", FL_CTRL + 'r', CMD(REPORT)},
        {"&Graph", FL_CTRL + 'g', CMD(GRAPH)}, {0},
    {"&Window", 0, 0, 0, FL_SUBMENU},
        {"&Cascade", 0, CMD(110)},
        {"Close &all", 0, CMD(111)}, {0},
    {"Loo&k", 0, 0, 0, FL_SUBMENU},
        {"Windows 3.11", 0, CMD(140 + WIN311), FL_MENU_RADIO},
        {"Windows 95", 0, CMD(140 + WIN95), FL_MENU_RADIO},
        {"Windows XP", 0, CMD(140 + WINXP), FL_MENU_RADIO},
        {"Mac System 7", 0, CMD(140 + MAC7), FL_MENU_RADIO},
        {"NeXTSTEP", 0, CMD(140 + NEXT), FL_MENU_RADIO},
        {"KDE 2", 0, CMD(140 + KDE2), FL_MENU_RADIO},
        {"GNOME 1", 0, CMD(140 + GNOME1), FL_MENU_RADIO},
        {"CDE / Motif", 0, CMD(140 + CDE), FL_MENU_RADIO},
        {0},
    {"Lan&guage", 0, 0, 0, FL_SUBMENU},
        {"English", 0, CMD(130), FL_MENU_RADIO},
        {"Română", 0, CMD(131), FL_MENU_RADIO},
        {"Русский", 0, CMD(132), FL_MENU_RADIO}, {0},
    {"&Help", 0, 0, 0, FL_SUBMENU},
        {"&About", 0, CMD(120)}, {0},
    {0}};

static const char *TOOLS[] = {"Items", "Movements", "To buy", "Count", "Report", "Graph"};
static ToolButton *tool_buttons[NWIN];
static Fl_Menu_Bar *menu_bar;

static void apply_labels() {
    static vector<const char *> english;
    if (english.empty()) for (auto &m : MENU) english.push_back(m.text);
    for (size_t i = 0; i < english.size(); i++) {
        long id = (long)MENU[i].user_data();
        if (id >= 130) { if (id == 130 + lang || id == 140 + look_id) MENU[i].set(); else MENU[i].clear(); }
        else if (english[i]) MENU[i].text = T(english[i]);
    }
    for (int i = 0; i < NWIN; i++) tool_buttons[i]->label(T(TOOLS[i]));
}

static void change_language(int l) {
    if (l == lang) return;
    lang = l;
    apply_labels();
    // Build the windows again, in the same places, with the new texts.
    struct Place { int which, x, y, w, h; bool max, min; };
    vector<Place> open;
    int front = -1;
    for (int i = 0; i < NWIN; i++) {
        Child *c = wins[i];
        if (!c) continue;
        if (c->shown() || c->minimized) {
            if (c == active_child) front = i;
            bool m = c->maximized;
            if (m) c->maximize();
            open.push_back({i, c->x(), c->y(), c->w(), c->h(), m, c->minimized});
        }
        wins[i] = nullptr;
        c->hide();
        delete c;
    }
    active_child = nullptr;
    for (auto &p : open) {
        open_window(p.which);
        wins[p.which]->resize(p.x, p.y, p.w, p.h);
        if (p.max) wins[p.which]->maximize();
        if (p.min) wins[p.which]->minimize();
    }
    if (front >= 0) open_window(front);
    refresh_all();
    root->redraw();
    write_config("language", lang == RO ? "ro" : lang == RU ? "ru" : "en");
}

static void change_look(int l) {
    look_id = l;
    apply_look();
    apply_labels();
    menu_bar->color(look().menu);
    root->redraw();
    desk->redraw();
    for (auto c : wins) if (c) c->redraw();
    write_config("look", look().name);
}
static void load_look() {
    string s = read_config("look");
    for (int i = 0; i < NLOOKS; i++) if (s == LOOKS[i].name) look_id = i;
    apply_look();
}

// Text fields use some Ctrl keys themselves, so look for menu shortcuts first.
static int dispatch(int e, Fl_Window *w) {
    if (e == FL_KEYBOARD && Fl::event_state(FL_CTRL) && !Fl::modal())
        if (const Fl_Menu_Item *m = MENU->test_shortcut()) {
            m->do_callback(root);
            return 1;
        }
    return Fl::handle_(e, w);
}

int main(int argc, char **argv) {
    load_language();
    const char *home = getenv("HOME");
    string dir = home ? home : ".", path = argc > 1 ? argv[1] : dir + "/pohreb/pohreb.txt";
    string old = dir + "/beshi/beshi.txt";      // this program was called Beshi before
    if (argc == 1 && !fs::exists(path) && fs::exists(old)) path = old;
    if (argc > 2 || path == "-h" || path == "--help") {
        printf("Usage: pohreb [path/to/pohreb.txt]\nDefault: ~/pohreb/pohreb.txt\n");
        return argc > 2;
    }
    try {
        db = Store::open(path);
    } catch (const std::exception &e) {
        fprintf(stderr, "Pohreb: %s\n", e.what());
        return 1;
    }
    wins.assign(NWIN, nullptr);

    Fl::scheme("none");
    Fl::background2(255, 255, 255);
    Fl::foreground(0, 0, 0);
    load_look();
    FL_NORMAL_SIZE = 13;
    fl_message_title_default("Pohreb");
    Fl_Window::default_xclass("Pohreb");

    root = new Fl_Double_Window(1000, 700);
    menu_bar = new Fl_Menu_Bar(0, 0, 1000, 26);
    menu_bar->box(FL_THIN_UP_BOX);
    menu_bar->color(look().menu);
    menu_bar->menu(MENU);
    auto tools = new Fl_Group(0, 26, 1000, 62);
    tools->box(FL_THIN_UP_BOX);
    for (int i = 0; i < NWIN; i++) tool_buttons[i] = new ToolButton(4 + 78 * i, 30, i, TOOLS[i]);
    apply_labels();
    tools->resizable(nullptr);
    tools->end();
    desk = new Desk(0, 88, 1000, 588);
    status = new Fl_Box(FL_THIN_DOWN_BOX, 0, 676, 1000, 24, "");
    status->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
    root->end();
    root->resizable(desk);
    root->size_range(700, 480);
    root->callback([](Fl_Widget *w, void *) {     // Escape must not close the program
        if (!(Fl::event() == FL_SHORTCUT && Fl::event_key() == FL_Escape)) w->hide();
    });
    refresh_all();
    Fl::event_dispatch(dispatch);
    root->show();
    open_window(ITEMS);
    return Fl::run();
}
