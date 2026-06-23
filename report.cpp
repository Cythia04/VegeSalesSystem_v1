#pragma warning(disable:4996)
#pragma warning(disable:4566)
#include "report.h"
#include "color.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <mysql.h>
using namespace std;
extern MYSQL* conn;

// Convert YYYY-MM-DD to readable "11 June 2026"
string prettyDate(const string& iso) {
    if (iso.length() < 10) return iso;
    string months[] = { "","January","February","March","April","May","June",
                     "July","August","September","October","November","December" };
    int m = stoi(iso.substr(5, 2));
    string d = iso.substr(8, 2);
    if (d[0] == '0') d = d.substr(1);
    return d + " " + months[m] + " " + iso.substr(0, 4);
}

// =================================================================
// 1. DAILY SALES SUMMARY  (separate day/month/year input)
// =================================================================
void dailyProfitSummary() {
    system("cls");cout << "\n";
    bTop();bLine("DAILY SALES SUMMARY");bMid();
    bLine("Select which day to view", CYN, GRY);
    bBot();

    string date = pickDate();   // separate D / M / Y fields

    system("cls");cout << "\n";
    bTop();bLine("DAILY SALES - " + prettyDate(date));bMid();

    string sq = "SELECT COUNT(*),COALESCE(SUM(TotalAmount),0),COALESCE(SUM(AmountReceived),0),COALESCE(SUM(ChangeDue),0) FROM sales WHERE DATE(SalesDate)='" + date + "'";
    if (mysql_query(conn, sq.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        if (res) {
            MYSQL_ROW row = mysql_fetch_row(res);
            int cnt = atoi(row[0]);
            double rev = atof(row[1]), cash = atof(row[2]), chg = atof(row[3]);
            mysql_free_result(res);
            if (!cnt) {
                ostringstream r;r << " " << GRY << "No sales found on this date." << RST;
                bDataRow(r.str());
            }
            else {
                // Summary box
                ostringstream r1, r2, r3, r4;
                r1 << " " << BOLD << "Total Transactions : " << YEL << BOLD << cnt << RST;
                r2 << " " << BOLD << "Total Revenue      : " << GRN << BOLD << fmtRM(rev) << RST;
                r3 << " " << BOLD << "Cash Collected     : " << CYN << fmtRM(cash) << RST;
                r4 << " " << BOLD << "Change Given       : " << YEL << fmtRM(chg) << RST;
                bDataRow(r1.str());bDataRow(r2.str());
                bDataRow(r3.str());bDataRow(r4.str());
                bThin();
                // Detail table
                ostringstream h;
                h << " " << YEL << BOLD << pad("Sale ID", 9) << RST
                    << CYN << pad("Time", 9) << RST
                    << WHT << BOLD << pad("Cashier", 14) << RST
                    << GRN << pad("Total(RM)", 12) << RST
                    << WHT << pad("Cash(RM)", 12) << RST
                    << YEL << "Change";
                bDataRow(h.str());
                bThin();
                string lq = "SELECT s.SalesID,TIME_FORMAT(s.SalesDate,'%H:%i'),u.Name,s.TotalAmount,s.AmountReceived,s.ChangeDue FROM sales s LEFT JOIN users u ON s.UserID=u.UserID WHERE DATE(s.SalesDate)='" + date + "' ORDER BY s.SalesDate";
                if (mysql_query(conn, lq.c_str()) == 0) {
                    MYSQL_RES* lr = mysql_store_result(conn);
                    while (MYSQL_ROW r = mysql_fetch_row(lr)) {
                        ostringstream ro;
                        ro << " " << YEL << BOLD << pad(r[0], 9) << RST
                            << CYN << pad(r[1] ? r[1] : "--", 9) << RST
                            << WHT << pad(r[2] ? r[2] : "?", 14) << RST
                            << GRN << BOLD << pad(fmt(atof(r[3])), 12) << RST
                            << WHT << pad(fmt(atof(r[4])), 12) << RST
                            << YEL << fmt(atof(r[5])) << RST;
                        bDataRow(ro.str());
                    }
                    mysql_free_result(lr);
                }
            }
        }
    }
    else msgSYS(mysql_error(conn));
    bBot();
    smartPause();
}

// =================================================================
// 2. TOP SELLING VEGETABLES
// =================================================================
void topSellingVegetables() {
    system("cls");cout << "\n";
    bTop();bLine("TOP SELLING VEGETABLES (All-Time)");bMid();
    ostringstream h;
    h << " " << YEL << BOLD << pad("Rank", 6) << RST
        << WHT << BOLD << pad("Vegetable", 24) << RST
        << CYN << pad("Sold(kg)", 13) << RST
        << GRN << "Revenue(RM)";
    bDataRow(h.str());bThin();
    string q = "SELECT p.product_name,SUM(sd.Quantity),SUM(sd.Subtotal) FROM sales_detail sd JOIN product p ON sd.ProductID=p.product_id GROUP BY p.product_name ORDER BY SUM(sd.Quantity) DESC LIMIT 10";
    if (mysql_query(conn, q.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        if (res) {
            int rank = 1;
            while (MYSQL_ROW row = mysql_fetch_row(res)) {
                string mc = rank == 1 ? YEL : rank == 2 ? GRY : rank == 3 ? "\033[33m" : WHT;
                string medal = rank == 1 ? "[1st]" : rank == 2 ? "[2nd]" : rank == 3 ? "[3rd]" : ("#" + to_string(rank));
                ostringstream r;
                r << " " << mc << BOLD << pad(medal, 6) << RST
                    << WHT << pad(row[0], 24) << RST
                    << CYN << pad(fmt(atof(row[1])) + " kg", 13) << RST
                    << GRN << BOLD << fmtRM(atof(row[2])) << RST;
                bDataRow(r.str());rank++;
            }
            mysql_free_result(res);
        }
    }
    else msgSYS(mysql_error(conn));
    bBot();
    smartPause();
}

// =================================================================
// 3. CRITICAL STOCK ALERT
// =================================================================
void criticalInventoryReport() {
    system("cls");cout << "\n";
    bTop(RED);bLine("CRITICAL STOCK ALERT", RED, RED);bMid(RED);
    ostringstream h;
    h << " " << YEL << BOLD << pad("ID", 8) << RST
        << WHT << BOLD << pad("Name", 24) << RST
        << RED << pad("Stock(kg)", 13) << RST
        << YEL << "Action Needed";
    bDataRow(h.str());bThin(RED);
    string q = "SELECT product_id,product_name,stock_quantity FROM product WHERE stock_quantity<=5.0 AND is_active=1 ORDER BY stock_quantity ASC";
    if (mysql_query(conn, q.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        if (res) {
            if (!mysql_num_rows(res)) {
                ostringstream r;r << " " << GRN << BOLD << "All stock levels healthy - no alerts!" << RST;
                bDataRow(r.str());
            }
            else {
                while (MYSQL_ROW row = mysql_fetch_row(res)) {
                    double s = atof(row[2]);
                    string sc = s <= 0 ? RED : YEL;
                    string msg = s <= 0 ? "OUT OF STOCK - Order now!" : "LOW - Reorder soon!";
                    ostringstream r;
                    r << " " << YEL << pad(row[0], 8) << RST
                        << WHT << pad(row[1], 24) << RST
                        << sc << BOLD << pad(fmt(s) + " kg", 13) << RST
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

// =================================================================
// 4. MONTHLY REVENUE SUMMARY (optional month filter)
// =================================================================
void monthlySalesSummary() {
    system("cls");cout << "\n";
    bTop();bLine("MONTHLY REVENUE SUMMARY");bMid();
    bLine("View a specific month, or all months", CYN, GRY);
    bBot();

    string month = pickMonth();   // empty = all months

    system("cls");cout << "\n";
    string title = month.empty() ? "MONTHLY REVENUE - All Months" : "MONTHLY REVENUE - " + month;
    bTop();bLine(title);bMid();
    ostringstream h;
    h << " " << YEL << BOLD << pad("Month", 10) << RST
        << CYN << pad("Sales", 6) << RST
        << GRN << pad("Revenue(RM)", 12) << RST
        << WHT << "Revenue Chart";
    bDataRow(h.str());bThin();

    // Validate month format YYYY-MM to prevent injection
    bool validMonth = month.empty() || (month.length() == 7 && month[4] == '-');
    if (!validMonth) { msgERR("Invalid month format."); smartPause(); return; }
    string q;
    if (month.empty())
        q = "SELECT DATE_FORMAT(SalesDate,'%Y-%m'),COUNT(*),SUM(TotalAmount),AVG(TotalAmount) FROM sales GROUP BY 1 ORDER BY 1 DESC LIMIT 24";
    else
        q = "SELECT DATE_FORMAT(SalesDate,'%Y-%m'),COUNT(*),SUM(TotalAmount),AVG(TotalAmount) FROM sales WHERE DATE_FORMAT(SalesDate,'%Y-%m')='" + month + "' GROUP BY 1";

    if (mysql_query(conn, q.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        if (res) {
            if (!mysql_num_rows(res)) {
                ostringstream r;r << " " << GRY << "No data for this period." << RST;bDataRow(r.str());
            }
            else {
                double grandTotal = 0;int grandCnt = 0;
                // First pass: find max revenue for bar scaling
                double maxRev = 0;
                MYSQL_ROW row;
                vector<vector<string>> rows;
                while ((row = mysql_fetch_row(res))) {
                    vector<string> rec = { row[0],row[1],row[2],row[3] };
                    rows.push_back(rec);
                    if (atof(row[2]) > maxRev) maxRev = atof(row[2]);
                }
                for (auto& rec : rows) {
                    ostringstream r;
                    r << " " << YEL << BOLD << pad(rec[0], 10) << RST
                        << CYN << pad(rec[1], 6) << RST
                        << GRN << BOLD << pad(fmt(atof(rec[2].c_str())), 12) << RST;
                    // bar: scale to max 28 chars
                    int barLen = maxRev > 0 ? (int)(atof(rec[2].c_str()) / maxRev * 28) : 0;
                    if (barLen < 1 && atof(rec[2].c_str())>0) barLen = 1;
                    r << GRN;
                    for (int b = 0;b < barLen;b++) r << "#";
                    r << RST;
                    bDataRow(r.str());
                    grandTotal += atof(rec[2].c_str());grandCnt += atoi(rec[1].c_str());
                }
                bThin();
                ostringstream g;
                g << " " << BOLD << "GRAND TOTAL: " << YEL << grandCnt << RST
                    << BOLD << " sales   Revenue: " << GRN << BOLD << fmtRM(grandTotal) << RST;
                bDataRow(g.str());
            }
            mysql_free_result(res);
        }
    }
    else msgSYS(mysql_error(conn));
    bBot();
    smartPause();
}

// =================================================================
// 5. SPOILAGE & LOSS REPORT
// =================================================================
void spoilageLossReport() {
    system("cls");cout << "\n";
    bTop(RED);bLine("SPOILAGE & LOSS REPORT", RED, RED);bMid(RED);
    ostringstream h;
    h << " " << WHT << BOLD << pad("Product", 26) << RST
        << RED << pad("Spoiled(kg)", 15) << RST
        << GRY << "Incidents";
    bDataRow(h.str());bThin(RED);
    string q = "SELECT product_name,SUM(quantity_spoiled),COUNT(*) FROM spoilage GROUP BY product_name ORDER BY SUM(quantity_spoiled) DESC";
    if (mysql_query(conn, q.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        double loss = 0;
        if (res) {
            if (!mysql_num_rows(res)) {
                ostringstream r;r << " " << GRN << "No spoilage recorded - excellent!" << RST;bDataRow(r.str());
            }
            else {
                while (MYSQL_ROW row = mysql_fetch_row(res)) {
                    double qty = atof(row[1]);
                    ostringstream r;
                    r << " " << WHT << pad(row[0], 26) << RST
                        << RED << BOLD << pad(fmt(qty) + " kg", 15) << RST
                        << GRY << row[2] << " times" << RST;
                    bDataRow(r.str());loss += qty;
                }
                bThin(RED);
                ostringstream t;t << " " << RED << BOLD << "TOTAL LOSS: " << fmt(loss) << " kg" << RST;
                bDataRow(t.str());
            }
            mysql_free_result(res);
        }
    }
    bBot(RED);
    smartPause();
}

// =================================================================
// 6. CURRENT STOCK VALUE
// =================================================================
void stockValueReport() {
    system("cls");cout << "\n";
    bTop(GRN);bLine("CURRENT STOCK VALUE REPORT", GRN, GRN);bMid(GRN);
    ostringstream h;
    h << " " << WHT << BOLD << pad("Product", 24) << RST
        << CYN << pad("Stock(kg)", 13) << RST
        << YEL << pad("Price/kg", 13) << RST
        << GRN << "Value(RM)";
    bDataRow(h.str());bThin(GRN);
    string q = "SELECT product_name,stock_quantity,price,(stock_quantity*price) FROM product WHERE is_active=1 ORDER BY (stock_quantity*price) DESC";
    if (mysql_query(conn, q.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        double tv = 0;
        if (res) {
            while (MYSQL_ROW row = mysql_fetch_row(res)) {
                double v = atof(row[3]);
                ostringstream r;
                r << " " << WHT << pad(row[0], 24) << RST
                    << CYN << pad(fmt(atof(row[1])) + " kg", 13) << RST
                    << YEL << pad(fmtRM(atof(row[2])), 13) << RST
                    << GRN << BOLD << fmtRM(v) << RST;
                bDataRow(r.str());tv += v;
            }
            bThin(GRN);
            ostringstream t;t << " " << GRN << BOLD << "TOTAL STOCK VALUE: " << fmtRM(tv) << RST;
            bDataRow(t.str());
            mysql_free_result(res);
        }
    }
    bBot(GRN);
    smartPause();
}

// =================================================================
// 7. PROFIT REPORT (revenue - cost)
// =================================================================
void profitReport() {
    system("cls");cout << "\n";
    bTop(GRN);bLine("PROFIT ANALYSIS REPORT", GRN, GRN);bMid(GRN);
    ostringstream h;
    h << " " << WHT << BOLD << pad("Vegetable", 22) << RST
        << CYN << pad("Sold(kg)", 11) << RST
        << YEL << pad("Revenue", 12) << RST
        << RED << pad("Cost", 12) << RST
        << GRN << "Profit";
    bDataRow(h.str());bThin(GRN);
    // revenue = sum(subtotal), cost = sum(qty * cost_price)
    string q = "SELECT p.product_name,SUM(sd.Quantity),SUM(sd.Subtotal),SUM(sd.Quantity*p.cost_price) "
        "FROM sales_detail sd JOIN product p ON sd.ProductID=p.product_id "
        "GROUP BY p.product_name ORDER BY (SUM(sd.Subtotal)-SUM(sd.Quantity*p.cost_price)) DESC";
    if (mysql_query(conn, q.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        double totRev = 0, totCost = 0;
        if (res) {
            if (!mysql_num_rows(res)) {
                ostringstream r;r << " " << GRY << "No sales data yet." << RST;bDataRow(r.str());
            }
            else {
                while (MYSQL_ROW row = mysql_fetch_row(res)) {
                    double rev = atof(row[2]), cost = atof(row[3]), profit = rev - cost;
                    string pc = profit >= 0 ? GRN : RED;
                    ostringstream r;
                    r << " " << WHT << pad(row[0], 22) << RST
                        << CYN << pad(fmt(atof(row[1])), 11) << RST
                        << YEL << pad(fmtRM(rev), 12) << RST
                        << RED << pad(fmtRM(cost), 12) << RST
                        << pc << BOLD << fmtRM(profit) << RST;
                    bDataRow(r.str());
                    totRev += rev;totCost += cost;
                }
                bThin(GRN);
                double totProfit = totRev - totCost;
                double margin = totRev > 0 ? (totProfit / totRev * 100) : 0;
                ostringstream t1, t2, t3, t4;
                t1 << " " << BOLD << "Total Revenue : " << YEL << BOLD << fmtRM(totRev) << RST;   bDataRow(t1.str());
                t2 << " " << BOLD << "Total Cost    : " << RED << BOLD << fmtRM(totCost) << RST;  bDataRow(t2.str());
                t3 << " " << BOLD << "NET PROFIT    : " << GRN << BOLD << fmtRM(totProfit) << RST;bDataRow(t3.str());
                t4 << " " << BOLD << "Profit Margin : " << CYN << BOLD << fmt(margin) << "%" << RST;bDataRow(t4.str());
            }
            mysql_free_result(res);
        }
    }
    else msgSYS(mysql_error(conn));
    bBot(GRN);
    smartPause();
}

// =================================================================
// REPORT MENU
// =================================================================
void reportMenu() {
    string ch = "";
    while (ch != "0") {
        system("cls");cout << "\n";
        bTop();bLine("REPORTS DASHBOARD");bMid();
        bOpt("1", "Daily Sales Summary       - View sales for any day");
        bOpt("2", "Top Selling Vegetables    - Best sellers ranking");
        bOpt("3", "Critical Stock Alert      - Items running low");
        bOpt("4", "Monthly Revenue Summary   - Month-by-month income");
        bOpt("5", "Spoilage & Loss Report    - Track wasted stock");
        bOpt("6", "Current Stock Value       - Total inventory worth");
        bOpt("7", "Profit Analysis           - Revenue vs cost & margin");
        bBlank();
        bOpt("0", "Back to Main Menu");
        bBot();
        bPrompt("Select report: ");cin >> ch;
        if (ch == "1")dailyProfitSummary();
        else if (ch == "2")topSellingVegetables();
        else if (ch == "3")criticalInventoryReport();
        else if (ch == "4")monthlySalesSummary();
        else if (ch == "5")spoilageLossReport();
        else if (ch == "6")stockValueReport();
        else if (ch == "7")profitReport();
        else if (ch == "0")break;
        else { msgERR("Invalid choice.");smartPause(); }
    }
}