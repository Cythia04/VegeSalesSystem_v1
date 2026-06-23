#pragma warning(disable:4996)
#pragma warning(disable:4566)
#include <iostream>
#include <mysql.h>
#include <string>
#include <iomanip>
#include <sstream>
#include <conio.h>
#include <chrono>
#include <windows.h>
#include "color.h"
#include "security.h"
#include "report.h"
#include "user.h"
#include "product.h"
#include "sales.h"
#include "spoilage.h"
using namespace std;

MYSQL* conn;
int    loggedInUserID = 0;
string loggedInUserName = "";
string loggedInUserRole = "";

// -- Masked password input -----------------------------------------
string getMaskedPassword() {
    string pw = ""; char ch; bool vis = false;
    auto last = chrono::steady_clock::now();
    while (true) {
        if (_kbhit()) {
            ch = _getch();
            if (ch == '\r') { if (vis)cout << "\b*";cout << "\n";break; }
            else if (ch == 8 || ch == 127) { if (!pw.empty()) { cout << "\b \b";pw.pop_back();vis = false; } }
            else { if (vis)cout << "\b*";pw += ch;cout << ch;vis = true;last = chrono::steady_clock::now(); }
        }
        if (vis) {
            auto e = chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now() - last).count();
            if (e >= 2000) { cout << "\b*";vis = false; }
        }
        Sleep(10);
    }
    return pw;
}

// -- DB connect ----------------------------------------------------
void connectDatabase() {
    conn = mysql_init(0);
    if (!mysql_real_connect(conn, "localhost", "root", "w0rk5H0p!@#123", "vegetablesalesdb", 3306, NULL, 0)) {
        msgSYS(string("Connection failed: ") + mysql_error(conn));
        system("pause");exit(1);
    }
}

// -----------------------------------------------------------------
// COVER PAGE
// -----------------------------------------------------------------
void coverPage() {
    system("cls"); cout << "\n";

    bTop(MAG);
    bBlank(MAG);
    bLine("UNIVERSITI TEKNIKAL MALAYSIA MELAKA", MAG, MAG);
    bLine("Fakulti Teknologi Maklumat & Komunikasi (FTMK)", MAG, CYN);
    bBlank(MAG);
    bThin(MAG);
    bBlank(MAG);
    bLine("VEGETABLE SALES MANAGEMENT SYSTEM", MAG, YEL);
    bBlank(MAG);
    bLine("BITU 2913 Workshop 1", MAG, GRY);
    bBlank(MAG);
    bThin(MAG);
    bBlank(MAG);
    bLine("PREPARED BY", MAG, WHT);
    bBlank(MAG);

    // Name - YELLOW
    {
        string lbl = " Name            : ";
        string val = "Cythia Tan Bei Ting";
        cout << MAG << BOLD << "|" << RST
            << YEL << BOLD << pad(lbl, 21) << RST
            << WHT << BOLD << pad(val, BW - 21) << RST
            << MAG << BOLD << "|" << RST << "\n";
    }
    // Matrix - CYAN
    {
        string lbl = " Matrix Number   : ";
        string val = "B032510110";
        cout << MAG << BOLD << "|" << RST
            << CYN << BOLD << pad(lbl, 21) << RST
            << WHT << BOLD << pad(val, BW - 21) << RST
            << MAG << BOLD << "|" << RST << "\n";
    }
    // Course - GREEN
    {
        string lbl = " Course          : ";
        string val = "BITU 2913 Workshop 1";
        cout << MAG << BOLD << "|" << RST
            << GRN << BOLD << pad(lbl, 21) << RST
            << WHT << BOLD << pad(val, BW - 21) << RST
            << MAG << BOLD << "|" << RST << "\n";
    }
    // Department - BLUE
    {
        string lbl = " Department      : ";
        string val = "FTMK";
        cout << MAG << BOLD << "|" << RST
            << BLU << BOLD << pad(lbl, 21) << RST
            << WHT << BOLD << pad(val, BW - 21) << RST
            << MAG << BOLD << "|" << RST << "\n";
    }
    // Supervisor - MAGENTA
    {
        string lbl = " Supervisor      : ";
        string val = "Ts. Dr. Mohd Fairuz Iskandar Bin Othman";
        cout << MAG << BOLD << "|" << RST
            << MAG << BOLD << pad(lbl, 21) << RST
            << WHT << BOLD << pad(val, BW - 21) << RST
            << MAG << BOLD << "|" << RST << "\n";
    }

    bBlank(MAG);
    bBot(MAG);

    cout << "\n" << CYN << " Press Enter to proceed to Login..." << RST;
    cin.get();
}
// -- Read-only views ----------------------------------------------
void viewProductsOnly() {
    system("cls");cout << "\n";
    bTop();bLine("PRODUCT CATALOG & PRICES");bMid();
    ostringstream h;
    h << " " << YEL << BOLD << pad("ID", 8) << RST
        << WHT << BOLD << pad("Name", 22) << RST
        << GRY << pad("Category", 18) << RST
        << GRN << pad("Price/kg", 10) << RST
        << CYN << pad("Stock(kg)", 10) << RST
        << WHT << "Status";
    bDataRow(h.str());
    bThin();
    string q = "SELECT product_id,product_name,category,price,stock_quantity FROM product WHERE is_active=1 ORDER BY category,product_name";
    if (mysql_query(conn, q.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        if (res) {
            int n = 0;string cc = "";
            while (MYSQL_ROW row = mysql_fetch_row(res)) {
                string cat = row[2];
                if (cc != cat) {
                    cc = cat;
                    ostringstream sep;
                    sep << " " << MAG << BOLD << "-- " << cat << " --" << RST;
                    bDataRow(sep.str());
                }
                double s = atof(row[4]);
                string sc = s <= 0 ? RED : s <= 5 ? YEL : GRN;
                string st = s <= 0 ? "EMPTY" : s <= 5 ? "LOW" : "OK";
                ostringstream r;
                r << " " << YEL << BOLD << pad(row[0], 8) << RST
                    << WHT << pad(row[1], 22) << RST
                    << GRY << pad(row[2], 18) << RST
                    << GRN << pad(fmtRM(atof(row[3])), 10) << RST
                    << sc << pad(fmt(s), 10) << RST
                    << sc << BOLD << st << RST;
                bDataRow(r.str());n++;
            }
            if (!n) { ostringstream r;r << " " << GRY << "No products found." << RST;bDataRow(r.str()); }
            mysql_free_result(res);
        }
    }
    bBot();
    smartPause();
}

void viewStockOnly() {
    system("cls");cout << "\n";
    bTop();bLine("CURRENT STOCK LEVELS");bMid();
    ostringstream h;
    h << " " << YEL << BOLD << pad("ID", 8) << RST
        << WHT << BOLD << pad("Name", 24) << RST
        << CYN << pad("Stock (kg)", 12) << RST
        << WHT << "Status";
    bDataRow(h.str());
    bThin();
    string q = "SELECT product_id,product_name,stock_quantity FROM product WHERE is_active=1 ORDER BY stock_quantity ASC";
    if (mysql_query(conn, q.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        if (res) {
            while (MYSQL_ROW row = mysql_fetch_row(res)) {
                double s = atof(row[2]);
                string sc = s <= 0 ? RED : s <= 5 ? YEL : GRN;
                string st = s <= 0 ? "OUT OF STOCK" : s <= 5 ? "CRITICAL LOW" : s <= 20 ? "Low" : "OK";
                ostringstream r;
                r << " " << YEL << pad(row[0], 8) << RST
                    << WHT << pad(row[1], 24) << RST
                    << sc << BOLD << pad(fmt(s) + " kg", 12) << RST
                    << sc << BOLD << st << RST;
                bDataRow(r.str());
            }
            mysql_free_result(res);
        }
    }
    bBot();
    smartPause();
}

void viewSalesOnly() {
    system("cls");cout << "\n";
    bTop();bLine("ALL SALES TRANSACTIONS (Latest 50)");bMid();
    ostringstream h;
    h << " " << YEL << BOLD << pad("ID", 7) << RST
        << GRY << pad("Date & Time", 18) << RST
        << GRN << pad("Total(RM)", 11) << RST
        << WHT << pad("Cash(RM)", 11) << RST
        << YEL << "Cashier";
    bDataRow(h.str());
    bThin();
    string q = "SELECT s.SalesID,DATE_FORMAT(s.SalesDate,'%Y-%m-%d %H:%i'),s.TotalAmount,s.AmountReceived,s.ChangeDue,u.Name FROM sales s LEFT JOIN users u ON s.UserID=u.UserID ORDER BY s.SalesDate DESC LIMIT 50";
    if (mysql_query(conn, q.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        if (res) {
            int n = 0;
            while (MYSQL_ROW row = mysql_fetch_row(res)) {
                ostringstream r;
                r << " " << YEL << BOLD << pad(row[0], 7) << RST
                    << GRY << pad(row[1], 18) << RST
                    << GRN << BOLD << pad(fmt(atof(row[2])), 11) << RST
                    << WHT << pad(fmt(atof(row[3])), 11) << RST
                    << YEL << (row[5] ? row[5] : "?") << RST;
                bDataRow(r.str());n++;
            }
            if (!n) msgINF("No records found.");
            mysql_free_result(res);
        }
    }
    bBot();
    smartPause();
}

void viewMySales() {
    system("cls");cout << "\n";
    bTop();bLine("MY SALES HISTORY");bMid();
    ostringstream h;
    h << " " << YEL << BOLD << pad("ID", 7) << RST
        << GRY << pad("Date & Time", 18) << RST
        << GRN << pad("Total(RM)", 12) << RST
        << WHT << pad("Cash(RM)", 12) << RST
        << YEL << "Change(RM)";
    bDataRow(h.str());
    bThin();
    string q = "SELECT SalesID,DATE_FORMAT(SalesDate,'%Y-%m-%d %H:%i'),TotalAmount,AmountReceived,ChangeDue FROM sales WHERE UserID=" + to_string(loggedInUserID) + " ORDER BY SalesDate DESC";
    if (mysql_query(conn, q.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        double total = 0;int n = 0;
        if (res) {
            while (MYSQL_ROW row = mysql_fetch_row(res)) {
                ostringstream r;
                r << " " << YEL << BOLD << pad(row[0], 7) << RST
                    << GRY << pad(row[1], 18) << RST
                    << GRN << BOLD << pad(fmt(atof(row[2])), 12) << RST
                    << WHT << pad(fmt(atof(row[3])), 12) << RST
                    << YEL << fmt(atof(row[4])) << RST;
                bDataRow(r.str());
                total += atof(row[2]);n++;
            }
            mysql_free_result(res);
        }
        bThin();
        ostringstream s;
        s << " " << BOLD << "Transactions: " << YEL << n << RST
            << BOLD << "   Total Revenue: " << GRN << fmtRM(total) << RST;
        bDataRow(s.str());
    }
    bBot();
    smartPause();
}

void viewInventoryReportsOnly() {
    system("cls");cout << "\n";
    bTop(RED);bLine("LOW STOCK ALERTS", RED, RED);bMid(RED);
    ostringstream h;
    h << " " << YEL << BOLD << pad("ID", 8) << RST
        << WHT << BOLD << pad("Name", 24) << RST
        << RED << pad("Stock(kg)", 12) << RST
        << YEL << "Alert";
    bDataRow(h.str());
    bThin(RED);
    string q = "SELECT product_id,product_name,stock_quantity FROM product WHERE stock_quantity<=5.0 AND is_active=1 ORDER BY stock_quantity ASC";
    if (mysql_query(conn, q.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        if (res) {
            if (!mysql_num_rows(res)) {
                ostringstream r;r << " " << GRN << BOLD << "All stock healthy - no alerts!" << RST;
                bDataRow(r.str());
            }
            else {
                while (MYSQL_ROW row = mysql_fetch_row(res)) {
                    double s = atof(row[2]);
                    string sc = s <= 0 ? RED : YEL;
                    string msg = s <= 0 ? "OUT OF STOCK - Order immediately!" : "CRITICAL LOW - Reorder soon!";
                    ostringstream r;
                    r << " " << YEL << pad(row[0], 8) << RST
                        << WHT << pad(row[1], 24) << RST
                        << sc << BOLD << pad(fmt(s) + " kg", 12) << RST
                        << sc << BOLD << msg << RST;
                    bDataRow(r.str());
                }
            }
            mysql_free_result(res);
        }
    }
    bBot(RED);
    smartPause();
}

// -- Dashboard snapshot (today's sales + low stock) ---------------
void showDashboardSnapshot() {
    // Today's sales
    int todayCount = 0; double todayRev = 0;
    string sq = "SELECT COUNT(*),COALESCE(SUM(TotalAmount),0) FROM sales WHERE DATE(SalesDate)=CURDATE()";
    if (mysql_query(conn, sq.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        if (res && mysql_num_rows(res) > 0) {
            MYSQL_ROW row = mysql_fetch_row(res);
            todayCount = atoi(row[0]); todayRev = atof(row[1]);
        }
        if (res) mysql_free_result(res);
    }
    // Low stock count
    int lowCount = 0;
    if (mysql_query(conn, "SELECT COUNT(*) FROM product WHERE stock_quantity<=5.0 AND is_active=1") == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        if (res && mysql_num_rows(res) > 0) {
            MYSQL_ROW row = mysql_fetch_row(res);
            lowCount = atoi(row[0]);
        }
        if (res) mysql_free_result(res);
    }
    // Display snapshot row
    ostringstream snap;
    snap << " " << CYN << BOLD << "TODAY: " << RST
        << YEL << todayCount << RST << WHT << " sales   " << RST
        << GRN << BOLD << fmtRM(todayRev) << RST;
    bDataRow(snap.str());
    // Low stock warning
    ostringstream alert;
    if (lowCount > 0)
        alert << " " << RED << BOLD << "! ALERT: " << lowCount << " item(s) low on stock - check Reports!" << RST;
    else
        alert << " " << GRN << "All stock levels healthy." << RST;
    bDataRow(alert.str());
}

// -- Main Menu ----------------------------------------------------
void mainMenu() {
    string ch = "";
    while (ch != "0") {
        system("cls");cout << "\n";
        bTop();
        bLine("VEGETABLE SALES MANAGEMENT SYSTEM");
        bThin();
        cout << CYN << BOLD << "|" << RST << " Logged in: " << WHT << BOLD << pad(loggedInUserName, 20) << RST << "   ";
        bBadge(loggedInUserRole);
        cout << "\n";
        bThin();
        showDashboardSnapshot();
        bMid();

        if (loggedInUserRole == "Admin") {
            bOpt("1", "Product Management    - Add / Edit / Delete vegetables");
            bOpt("2", "Stock Management      - Restock & adjust inventory");
            bOpt("3", "Spoilage Management   - Record waste & losses");
            bOpt("4", "Sales Terminal        - Process customer transactions");
            bOpt("5", "Reports Generation     - Sales, profit & stock reports");
            bOpt("6", "User Management       - Manage staff accounts");
        }
        else if (loggedInUserRole == "Manager") {
            bOpt("1", "View Product Catalog");
            bOpt("2", "View Stock Levels");
            bOpt("3", "View All Sales");
            bOpt("4", "Reports");
        }
        else if (loggedInUserRole == "Cashier") {
            bOpt("1", "View Product Prices");
            bOpt("2", "Sales Terminal");
            bOpt("3", "My Sales History");
        }
        else if (loggedInUserRole == "Inventory") {
            bOpt("1", "Product Management");
            bOpt("2", "Stock Management");
            bOpt("3", "Spoilage Management");
            bOpt("4", "Inventory Reports");
        }
        bBlank();
        bOpt("0", "Logout");
        bBot();
        bPrompt("Select: ");cin >> ch;
        if (cin.fail()) { cin.clear();cin.ignore(10000, '\n');continue; }

        if (ch == "0") {
            cout << YEL << "\n  Goodbye, " << loggedInUserName << "! Terima kasih.\n" << RST;
            Sleep(800);break;
        }
        if (loggedInUserRole == "Admin") {
            if (ch == "1")productMenu();
            else if (ch == "2")updateStock();
            else if (ch == "3")spoilageMenu();
            else if (ch == "4")salesTerminal();
            else if (ch == "5")reportMenu();
            else if (ch == "6")userMenu();
            else { msgERR("Invalid option.");smartPause(); }
        }
        else if (loggedInUserRole == "Manager") {
            if (ch == "1")viewProductsOnly();
            else if (ch == "2")viewStockOnly();
            else if (ch == "3")viewSalesOnly();
            else if (ch == "4")reportMenu();
            else { msgERR("Invalid option.");smartPause(); }
        }
        else if (loggedInUserRole == "Cashier") {
            if (ch == "1")viewProductsOnly();
            else if (ch == "2")salesTerminal();
            else if (ch == "3")viewMySales();
            else { msgERR("Invalid option.");smartPause(); }
        }
        else if (loggedInUserRole == "Inventory") {
            if (ch == "1")productMenu();
            else if (ch == "2")updateStock();
            else if (ch == "3")spoilageMenu();
            else if (ch == "4")reportMenu();
            else { msgERR("Invalid option.");smartPause(); }
        }
    }
}

// -- Login --------------------------------------------------------
void loginSystem() {
    string user, pass;bool ok = false;
    while (!ok) {
        system("cls");cout << "\n";
        bTop();
        bBlank();
        bLine("VEGETABLE SALES MANAGEMENT SYSTEM", CYN, YEL);
        bBlank();
        bThin();
        bBlank();
        bLine("PLEASE LOGIN", CYN, WHT);
        bBlank();
        bBot();

        bPrompt("Username : ");
        cin >> ws;getline(cin, user);
        bPrompt("Password : ");
        pass = getMaskedPassword();

        string h = SHA256::hash(pass);
        char safe[512];
        mysql_real_escape_string(conn, safe, user.c_str(), (unsigned long)user.length());
        string q = "SELECT UserID,Name,Role,PasswordHash FROM users WHERE Name='" + string(safe) + "' AND isActive=1";

        if (mysql_query(conn, q.c_str()) == 0) {
            MYSQL_RES* res = mysql_store_result(conn);
            if (res && mysql_num_rows(res) > 0) {
                MYSQL_ROW row = mysql_fetch_row(res);
                if (h == string(row[3])) {
                    ok = true;
                    loggedInUserID = atoi(row[0]);
                    loggedInUserName = row[1];
                    loggedInUserRole = row[2];
                    cout << "\n";
                    bTop(GRN);
                    bLine("LOGIN SUCCESSFUL", GRN, GRN);
                    bLine("Welcome, " + loggedInUserName + "!", GRN, WHT);
                    bBot(GRN);
                    Sleep(1000);
                    mainMenu();
                }
                else { msgERR("Incorrect password.");smartPause(); }
            }
            else { msgERR("Username not found.");smartPause(); }
            if (res)mysql_free_result(res);
        }
        else { msgSYS(mysql_error(conn));smartPause();exit(1); }
    }
}

// -- Entry point --------------------------------------------------
int main() {
    enableColour();
    connectDatabase();
    coverPage();
    loginSystem();
    mysql_close(conn);
    return 0;
}