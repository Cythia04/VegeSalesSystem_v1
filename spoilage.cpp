#pragma warning(disable:4996)
#pragma warning(disable:4566)
#include "spoilage.h"
#include "report.h"
#include "color.h"
#include <iostream>
#include <string>
#include <iomanip>
#include <mysql.h>
using namespace std;
extern MYSQL* conn;

void recordSpoilage() {
    system("cls");cout << "\n";
    bTop();bLine("RECORD SPOILAGE / WASTE");bMid();
    ostringstream h;
    h << " " << YEL << BOLD << pad("ID", 8) << RST << WHT << BOLD << pad("Name", 24) << RST << CYN << "Stock(kg)";
    bDataRow(h.str());bThin();
    string vq = "SELECT product_id,product_name,stock_quantity FROM product WHERE is_active=1 ORDER BY product_id";
    if (mysql_query(conn, vq.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        if (res) {
            while (MYSQL_ROW row = mysql_fetch_row(res)) {
                double s = atof(row[2]);
                string sc = s <= 0 ? RED : s <= 5 ? YEL : GRN;
                ostringstream r;
                r << " " << YEL << pad(row[0], 8) << RST << WHT << pad(row[1], 24) << RST
                    << sc << BOLD << fmt(s) << " kg" << RST;
                bDataRow(r.str());
            }
            mysql_free_result(res);
        }
    }
    bBot();
    cout << GRY << "\n  Type '0' to cancel.\n" << RST;
    bPrompt("Product ID: ");string pid;cin >> ws;getline(cin, pid);
    if (pid == "0")return;

    char sID[50];mysql_real_escape_string(conn, sID, pid.c_str(), (unsigned long)pid.length());
    string cq = "SELECT product_name,stock_quantity FROM product WHERE product_id='" + string(sID) + "' AND is_active=1";
    if (mysql_query(conn, cq.c_str()) != 0) { msgSYS(mysql_error(conn));smartPause();return; }
    MYSQL_RES* res = mysql_store_result(conn);
    if (!res || mysql_num_rows(res) == 0) { msgERR("Product not found.");if (res)mysql_free_result(res);smartPause();return; }
    MYSQL_ROW row = mysql_fetch_row(res);
    string pname = row[0];double cur = atof(row[1]);mysql_free_result(res);

    cout << GRN << "\n  " << pname << RST << "   Current stock: " << CYN << BOLD << fmt(cur) << " kg" << RST << "\n\n";
    bPrompt("Quantity spoiled (kg): ");double qty;cin >> qty;
    if (cin.fail() || qty <= 0) { cin.clear();cin.ignore(10000, '\n');msgERR("Invalid.");smartPause();return; }
    if (qty > cur) { msgERR("Cannot spoil more than current stock (" + fmt(cur) + " kg).");smartPause();return; }

    cout << "\n";
    bTop();bLine("REASON FOR SPOILAGE");bMid();
    bOpt("1", "Expired / Overripe");
    bOpt("2", "Damaged in transit");
    bOpt("3", "Storage damage");
    bOpt("4", "Pest / Disease");
    bOpt("5", "Other");
    bBot();
    bPrompt("Choice (1-5): ");int rc;cin >> rc;
    if (cin.fail() || rc < 1 || rc>5) { cin.clear();cin.ignore(10000, '\n');msgERR("Invalid.");smartPause();return; }
    string reasons[] = { "","Expired/Overripe","Damaged in transit","Storage damage","Pest/Disease","Other" };
    string reason = reasons[rc];

    cout << RED << "\n  Confirm: Record " << fmt(qty) << " kg of " << pname << " as spoiled? (Y/N): " << RST;
    char cf;cin >> cf;
    if (cf != 'Y' && cf != 'y') { msgINF("Cancelled.");smartPause();return; }

    char sn[200], sr[100];
    mysql_real_escape_string(conn, sn, pname.c_str(), (unsigned long)pname.length());
    mysql_real_escape_string(conn, sr, reason.c_str(), (unsigned long)reason.length());
    string iq = "INSERT INTO spoilage(product_id,product_name,quantity_spoiled,reason) VALUES('"
        + string(sID) + "','" + string(sn) + "'," + fmt(qty) + ",'" + string(sr) + "')";
    if (mysql_query(conn, iq.c_str()) != 0) { msgSYS(mysql_error(conn));smartPause();return; }
    mysql_query(conn, ("UPDATE product SET stock_quantity=stock_quantity-" + fmt(qty) + " WHERE product_id='" + string(sID) + "'").c_str());
    msgOK(fmt(qty) + " kg of " + pname + " recorded as spoiled. Stock updated.");
    smartPause();
}

void viewSpoilageHistory() {
    system("cls");cout << "\n";
    bTop(RED);bLine("SPOILAGE HISTORY", RED, RED);bMid(RED);
    ostringstream h;
    h << " " << GRY << pad("ID", 5) << RST << WHT << BOLD << pad("Product", 22) << RST
        << RED << pad("Qty(kg)", 10) << RST << YEL << pad("Reason", 22) << RST << GRY << "Date";
    bDataRow(h.str());bThin(RED);
    string q = "SELECT spoilage_id,product_name,quantity_spoiled,reason,spoilage_date FROM spoilage ORDER BY spoilage_date DESC";
    if (mysql_query(conn, q.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        double loss = 0;int n = 0;
        if (res) {
            if (!mysql_num_rows(res)) {
                ostringstream r;r << " " << GRN << "No spoilage records." << RST;bDataRow(r.str());
            }
            else {
                while (MYSQL_ROW row = mysql_fetch_row(res)) {
                    ostringstream r;
                    r << " " << GRY << pad(row[0], 5) << RST
                        << WHT << pad(row[1], 22) << RST
                        << RED << BOLD << pad(fmt(atof(row[2])) + " kg", 10) << RST
                        << YEL << pad(row[3], 22) << RST
                        << GRY << row[4] << RST;
                    bDataRow(r.str());
                    loss += atof(row[2]);n++;
                }
                bThin(RED);
                ostringstream tot;
                tot << " " << RED << BOLD << "Total spoilage: " << fmt(loss) << " kg across " << n << " incidents." << RST;
                bDataRow(tot.str());
            }
            mysql_free_result(res);
        }
    }
    bBot(RED);smartPause();
}

// =================================================================
// VIEW SPOILAGE BY DAY (daily log)
// =================================================================
void viewDailySpoilage() {
    system("cls");cout << "\n";
    bTop();bLine("DAILY SPOILAGE LOG");bMid();
    bLine("View spoilage for a specific day", CYN, GRY);
    bBot();

    string date = pickDate();

    system("cls");cout << "\n";
    bTop(RED);bLine("SPOILAGE LOG - " + prettyDate(date), RED, RED);bMid(RED);

    // Summary first
    string sq = "SELECT COUNT(*),COALESCE(SUM(quantity_spoiled),0) FROM spoilage WHERE DATE(spoilage_date)='" + date + "'";
    if (mysql_query(conn, sq.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        if (res) {
            MYSQL_ROW row = mysql_fetch_row(res);
            int cnt = atoi(row[0]); double total = atof(row[1]);
            mysql_free_result(res);
            if (!cnt) {
                ostringstream r;r << " " << GRN << "No spoilage recorded on this date." << RST;
                bDataRow(r.str());
            }
            else {
                ostringstream r1, r2;
                r1 << " " << BOLD << "Total Incidents   : " << YEL << BOLD << cnt << RST;   bDataRow(r1.str());
                r2 << " " << BOLD << "Total Spoiled     : " << RED << BOLD << fmt(total) << " kg" << RST; bDataRow(r2.str());
                bThin(RED);
                // Detail table header
                ostringstream h;
                h << " " << YEL << BOLD << pad("ID", 5) << RST
                    << WHT << BOLD << pad("Product", 22) << RST
                    << RED << pad("Qty(kg)", 10) << RST
                    << YEL << pad("Reason", 24) << RST
                    << GRY << "Time";
                bDataRow(h.str());bThin(RED);
                // Detail rows
                string dq = "SELECT spoilage_id,product_name,quantity_spoiled,reason,"
                    "TIME_FORMAT(spoilage_date,'%H:%i:%s') "
                    "FROM spoilage WHERE DATE(spoilage_date)='" + date + "' "
                    "ORDER BY spoilage_date ASC";
                if (mysql_query(conn, dq.c_str()) == 0) {
                    MYSQL_RES* dr = mysql_store_result(conn);
                    if (dr) {
                        while (MYSQL_ROW r = mysql_fetch_row(dr)) {
                            ostringstream ro;
                            ro << " " << GRY << pad(r[0], 5) << RST
                                << WHT << pad(r[1], 22) << RST
                                << RED << BOLD << pad(fmt(atof(r[2])) + " kg", 10) << RST
                                << YEL << pad(r[3], 24) << RST
                                << GRY << (r[4] ? r[4] : "--") << RST;
                            bDataRow(ro.str());
                        }
                        mysql_free_result(dr);
                    }
                }
                else msgSYS(mysql_error(conn));
            }
        }
    }
    else msgSYS(mysql_error(conn));
    bBot(RED);
    smartPause();
}

// =================================================================
// VIEW SPOILAGE SUMMARY BY DATE RANGE
// =================================================================
void viewSpoilageByDateRange() {
    system("cls");cout << "\n";
    bTop();bLine("SPOILAGE SUMMARY BY DATE");bMid();
    bLine("Shows total spoilage grouped by day", CYN, GRY);
    bBot();

    cout << "\n" << CYN << BOLD << " From date:" << RST << "\n";
    string dateFrom = pickDate();
    cout << "\n" << CYN << BOLD << " To date:" << RST << "\n";
    string dateTo = pickDate();

    system("cls");cout << "\n";
    bTop(RED);
    bLine("SPOILAGE: " + prettyDate(dateFrom) + " to " + prettyDate(dateTo), RED, RED);
    bMid(RED);
    ostringstream h;
    h << " " << YEL << BOLD << pad("Date", 13) << RST
        << CYN << pad("Incidents", 12) << RST
        << RED << pad("Total Spoiled", 16) << RST
        << WHT << "Items Affected";
    bDataRow(h.str());bThin(RED);

    string q = "SELECT DATE(spoilage_date),COUNT(*),SUM(quantity_spoiled),"
        "COUNT(DISTINCT product_name) "
        "FROM spoilage "
        "WHERE DATE(spoilage_date) BETWEEN '" + dateFrom + "' AND '" + dateTo + "' "
        "GROUP BY DATE(spoilage_date) ORDER BY DATE(spoilage_date) ASC";

    if (mysql_query(conn, q.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        if (res) {
            if (!mysql_num_rows(res)) {
                ostringstream r;r << " " << GRN << "No spoilage in this date range." << RST;
                bDataRow(r.str());
            }
            else {
                double grandTotal = 0; int grandInc = 0;
                while (MYSQL_ROW row = mysql_fetch_row(res)) {
                    double qty = atof(row[2]);
                    ostringstream r;
                    r << " " << YEL << BOLD << pad(row[0], 13) << RST
                        << CYN << pad(string(row[1]) + " times", 12) << RST
                        << RED << BOLD << pad(fmt(qty) + " kg", 16) << RST
                        << WHT << row[3] << " product(s)" << RST;
                    bDataRow(r.str());
                    grandTotal += qty; grandInc += atoi(row[1]);
                }
                bThin(RED);
                ostringstream t1, t2;
                t1 << " " << BOLD << "Total Incidents : " << YEL << BOLD << grandInc << RST;
                t2 << " " << BOLD << "Total Loss      : " << RED << BOLD << fmt(grandTotal) << " kg" << RST;
                bDataRow(t1.str()); bDataRow(t2.str());
            }
            mysql_free_result(res);
        }
    }
    else msgSYS(mysql_error(conn));
    bBot(RED);
    smartPause();
}

void spoilageMenu() {
    int ch = -1;
    while (ch != 0) {
        system("cls");cout << "\n";
        bTop();bLine("SPOILAGE MANAGEMENT");bMid();
        bOpt("1", "Record Spoilage / Waste");
        bOpt("2", "View All Spoilage History");
        bOpt("3", "View Daily Spoilage Log     - by specific day");
        bOpt("4", "View Spoilage by Date Range - from/to summary");
        bBlank();
        bOpt("0", "Back");
        bBot();
        bPrompt("Select: ");cin >> ch;
        if (cin.fail()) { cin.clear();cin.ignore(10000, '\n');ch = -1; }
        switch (ch) {
        case 1:recordSpoilage();break;
        case 2:viewSpoilageHistory();break;
        case 3:viewDailySpoilage();break;
        case 4:viewSpoilageByDateRange();break;
        case 0:break;
        default:msgERR("Invalid.");smartPause();
        }
    }
}