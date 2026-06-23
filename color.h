#pragma once
#pragma warning(disable:4996)
#pragma warning(disable:4566)
#include <windows.h>
#include <iostream>
#include <string>
#include <iomanip>
#include <sstream>
#include <ctime>

// ====== COLOURS ==================================================
#define RST   "\033[0m"
#define BOLD  "\033[1m"
#define RED   "\033[91m"
#define GRN   "\033[92m"
#define YEL   "\033[93m"
#define BLU   "\033[94m"
#define MAG   "\033[95m"
#define CYN   "\033[96m"
#define WHT   "\033[97m"
#define GRY   "\033[90m"
#define BGRED "\033[41m"
#define BGGRN "\033[42m"
#define BGBLU "\033[44m"
#define BGYEL "\033[43m"
#define BGCYN "\033[46m"
#define BGMAG "\033[45m"

// ====== LAYOUT ===================================================
#define BW 73

// ====== NUMBER FORMATTING ========================================
inline std::string fmt(double v, int dp = 2) {
    std::ostringstream o;
    o << std::fixed << std::setprecision(dp) << v;
    return o.str();
}
inline std::string fmtRM(double v) { return "RM " + fmt(v); }
inline std::string pad(std::string s, int w) {
    if ((int)s.length() > w) return s.substr(0, w);
    return s + std::string(w - (int)s.length(), ' ');
}

// ====== ENABLE ANSI ==============================================
inline void enableColour() {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD m = 0; GetConsoleMode(h, &m);
    SetConsoleMode(h, m | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    system("mode con: cols=77 lines=45");
}

// ====== BOX DRAWING (ASCII-safe) =================================
// Using + - | instead of unicode box chars to avoid C4566 warnings
#define BOX_H  '='
#define BOX_V  '|'
#define BOX_TL '+'
#define BOX_TR '+'
#define BOX_BL '+'
#define BOX_BR '+'
#define BOX_TM '+'
#define BOX_BM '+'
#define BOX_LM '+'
#define BOX_RM '+'
#define SEP_H  '-'

inline void bTop(const char* c = CYN) {
    std::cout << c << BOLD << "+" << std::string(BW, '=') << "+" << RST << "\n";
}
inline void bBot(const char* c = CYN) {
    std::cout << c << BOLD << "+" << std::string(BW, '=') << "+" << RST << "\n";
}
inline void bMid(const char* c = CYN) {
    std::cout << c << BOLD << "+" << std::string(BW, '=') << "+" << RST << "\n";
}
inline void bThin(const char* c = CYN) {
    std::cout << c << "+" << std::string(BW, '-') << "+" << RST << "\n";
}
inline void bBlank(const char* c = CYN) {
    std::cout << c << BOLD << "|" << RST << std::string(BW, ' ')
        << c << BOLD << "|" << RST << "\n";
}
inline void bLine(const std::string& txt,
    const char* border = CYN,
    const char* tc = WHT) {
    int p = (BW - (int)txt.length()) / 2;
    if (p < 0) p = 0;
    int r = BW - (int)txt.length() - p;
    if (r < 0) r = 0;
    std::cout << border << BOLD << "|" << RST
        << tc << BOLD << std::string(p, ' ') << txt << std::string(r, ' ') << RST
        << border << BOLD << "|" << RST << "\n";
}
inline void bRow(const std::string& content, const char* border = CYN) {
    std::string s = content;
    if ((int)s.length() > BW) s = s.substr(0, BW);
    else s += std::string(BW - (int)s.length(), ' ');
    std::cout << border << BOLD << "|" << RST << s
        << border << BOLD << "|" << RST << "\n";
}
inline void bDataRow(const std::string& ansi_line) {
    std::cout << CYN << BOLD << "|" << RST
        << ansi_line
        << CYN << BOLD << "|" << RST << "\n";
}

// ====== SECTION TITLE ============================================
inline void printTitle(const std::string& title,
    const char* bc = CYN,
    const char* tc = YEL) {
    bTop(bc); bBlank(bc); bLine(title, bc, tc); bBlank(bc); bBot(bc);
}

// ====== MENU OPTION ==============================================
inline void bOpt(const std::string& num, const std::string& label) {
    std::cout << CYN << BOLD << "|" << RST
        << "  " << YEL << BOLD << "[" << num << "]" << RST
        << "  " << WHT << pad(label, BW - 7) << RST
        << CYN << BOLD << "|" << RST << "\n";
}

// ====== PROMPTS ==================================================
inline void bPrompt(const std::string& label) {
    std::cout << CYN << " ==> " << RST << BOLD << label << RST;
}

// ====== MESSAGES =================================================
inline void msgOK(const std::string& m) {
    std::cout << "\n " << BGGRN << WHT << BOLD << " OK " << RST
        << GRN << " " << m << RST << "\n";
}
inline void msgERR(const std::string& m) {
    std::cout << "\n " << BGRED << WHT << BOLD << " ERR " << RST
        << RED << " " << m << RST << "\n";
}
inline void msgINF(const std::string& m) {
    std::cout << "\n " << BGCYN << WHT << BOLD << " INFO " << RST
        << CYN << " " << m << RST << "\n";
}
inline void msgWRN(const std::string& m) {
    std::cout << "\n " << BGYEL << WHT << BOLD << " WARN " << RST
        << YEL << " " << m << RST << "\n";
}
inline void msgSYS(const std::string& m) {
    std::cout << "\n " << BGRED << WHT << BOLD << " SYS ERR " << RST
        << RED << " " << m << RST << "\n";
}

// ====== ROLE BADGE ===============================================
inline void bBadge(const std::string& role) {
    if (role == "Admin")     std::cout << BGRED << WHT << BOLD << " * ADMIN " << RST;
    else if (role == "Manager")   std::cout << BGBLU << WHT << BOLD << " * MANAGER " << RST;
    else if (role == "Cashier")   std::cout << BGGRN << WHT << BOLD << " * CASHIER " << RST;
    else if (role == "Inventory") std::cout << BGYEL << WHT << BOLD << " * INVENTORY " << RST;
    else std::cout << role;
}

// ====== SMART PAUSE ==============================================
inline void smartPause() {
    std::cout << "\n" << GRY << " Press Enter to continue..." << RST;
    if (std::cin.peek() == '\n') std::cin.ignore();
    std::cin.get();
}

// ====== DATE HELPERS =============================================
inline std::string todayStr() {
    time_t now = time(0);
    tm t_info;
    localtime_s(&t_info, &now);   // safe version
    char buf[11];
    strftime(buf, sizeof(buf), "%Y-%m-%d", &t_info);
    return std::string(buf);
}


// Pick date with SEPARATE day/month/year inputs (no slashes needed)
// Press Enter on day to use today's date
inline std::string pickDate() {
    std::cout << "\n" << CYN << " Enter date " << GRY << "(or just press Enter for TODAY)" << RST << "\n";
    std::cout << CYN << " ==> " << RST << BOLD << "Day   (1-31)  : " << RST;
    std::string d;
    if (std::cin.peek() == '\n') std::cin.ignore();
    std::getline(std::cin, d);
    if (d.empty()) return todayStr();   // Enter = today

    std::cout << CYN << " ==> " << RST << BOLD << "Month (1-12)  : " << RST;
    std::string m; std::getline(std::cin, m);
    std::cout << CYN << " ==> " << RST << BOLD << "Year  (e.g 2026): " << RST;
    std::string y; std::getline(std::cin, y);

    if (m.empty() || y.empty()) return todayStr();
    if (y.length() == 2) y = "20" + y;
    if (d.length() == 1) d = "0" + d;
    if (m.length() == 1) m = "0" + m;
    return y + "-" + m + "-" + d;
}

// Pick month only (for monthly reports) -> returns YYYY-MM
inline std::string pickMonth() {
    std::cout << "\n" << CYN << " Enter month " << GRY << "(or just press Enter for ALL months)" << RST << "\n";
    std::cout << CYN << " ==> " << RST << BOLD << "Month (1-12)  : " << RST;
    std::string m;
    if (std::cin.peek() == '\n') std::cin.ignore();
    std::getline(std::cin, m);
    if (m.empty()) return "";   // empty = all months

    std::cout << CYN << " ==> " << RST << BOLD << "Year  (e.g 2026): " << RST;
    std::string y; std::getline(std::cin, y);
    if (y.empty()) return "";
    if (y.length() == 2) y = "20" + y;
    if (m.length() == 1) m = "0" + m;
    return y + "-" + m;
}

// Current date AND time as "YYYY-MM-DD HH:MM:SS"
inline std::string nowDateTime() {
    time_t now = time(0);
    tm t_info;
    localtime_s(&t_info, &now);
    char buf[20];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &t_info);
    return std::string(buf);
}

// Current time only as "HH:MM:SS" (for display)
inline std::string nowTime() {
    time_t now = time(0);
    tm t_info;
    localtime_s(&t_info, &now);
    char buf[10];
    strftime(buf, sizeof(buf), "%H:%M:%S", &t_info);
    return std::string(buf);
}

inline std::string smartDate(const std::string& prompt) {
    std::cout << CYN << " ==> " << RST << BOLD << prompt << RST
        << GRY << "  (DD/MM/YYYY or Enter=today): " << RST;
    std::string in;
    if (std::cin.peek() == '\n') std::cin.ignore();
    std::getline(std::cin, in);
    if (in.empty()) return todayStr();
    for (char& c : in) if (c == '-') c = '/';
    std::istringstream ss(in);
    std::string d, m, y;
    std::getline(ss, d, '/');
    std::getline(ss, m, '/');
    std::getline(ss, y, '/');
    if (d.empty() || m.empty() || y.empty()) return todayStr();
    if (y.length() == 2) y = "20" + y;
    if (d.length() == 1) d = "0" + d;
    if (m.length() == 1) m = "0" + m;
    return y + "-" + m + "-" + d;
}