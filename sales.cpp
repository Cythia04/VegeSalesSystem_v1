#pragma warning(disable:4996)
#include "sales.h"
#include "color.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <mysql.h>
#include <ctime>
#include <cmath>
using namespace std;
extern MYSQL* conn;
extern int    loggedInUserID;
extern string loggedInUserName;

struct CartItem { string id, name; double price, qty, sub; };

void salesTerminal() {
    vector<CartItem> cart; double total = 0;
    string date = todayStr();
    string startTime = nowTime();

    while (true) {
        system("cls");cout << "\n";
        bTop();bLine("SALES TERMINAL  (POS)");bMid();

        // info row
        ostringstream inf;
        inf << " Cashier: " << WHT << BOLD << pad(loggedInUserName, 20) << RST
            << GRY << "Date: " << RST << WHT << date << RST;
        bDataRow(inf.str());
        bThin();

        // cart header
        ostringstream ch;
        ch << " " << GRY << pad("No", 4) << RST
            << YEL << BOLD << pad("ID", 8) << RST
            << WHT << BOLD << pad("Name", 20) << RST
            << GRN << pad("Price/kg", 10) << RST
            << CYN << pad("Qty(kg)", 9) << RST
            << GRN << "Subtotal(RM)";
        bDataRow(ch.str());
        bThin();

        if (cart.empty()) {
            ostringstream r;r << " " << GRY << "(cart is empty)" << RST;
            bDataRow(r.str());
        }
        else {
            int i = 1;
            for (const auto& it : cart) {
                ostringstream r;
                r << " " << GRY << pad(to_string(i++), 4) << RST
                    << YEL << BOLD << pad(it.id, 8) << RST
                    << WHT << pad(it.name.substr(0, 19), 20) << RST
                    << GRN << pad(fmt(it.price), 10) << RST
                    << CYN << pad(fmt(it.qty), 9) << RST
                    << GRN << BOLD << fmt(it.sub) << RST;
                bDataRow(r.str());
            }
        }
        bMid();
        ostringstream gt;
        gt << " " << BOLD << "Items: " << YEL << cart.size() << RST
            << BOLD << "     Grand Total: " << GRN << BOLD << fmtRM(total) << RST;
        bDataRow(gt.str());
        bThin();
        bOpt("1", "Add item");
        bOpt("2", "Remove item");
        bOpt("3", "Edit item quantity");
        bOpt("4", "Checkout & Pay");
        bOpt("0", "Cancel transaction");
        bBot();
        bPrompt("Choice: ");string cho;cin >> cho;

        // -- ADD --------------------------------------------------
        if (cho == "1") {
            system("cls");cout << "\n";
            bTop();bLine("AVAILABLE PRODUCTS");bMid();
            ostringstream hh;
            hh << " " << YEL << BOLD << pad("ID", 8) << RST
                << WHT << BOLD << pad("Name", 22) << RST
                << GRY << pad("Category", 18) << RST
                << GRN << pad("Price/kg", 10) << RST
                << CYN << "Stock(kg)";
            bDataRow(hh.str());bThin();
            string lq = "SELECT product_id,product_name,category,price,stock_quantity FROM product WHERE is_active=1 AND stock_quantity>0 ORDER BY product_id";
            if (mysql_query(conn, lq.c_str()) == 0) {
                MYSQL_RES* res = mysql_store_result(conn);
                if (res) {
                    while (MYSQL_ROW row = mysql_fetch_row(res)) {
                        double s = atof(row[4]);
                        string sc = s <= 5 ? YEL : GRN;
                        ostringstream r;
                        r << " " << YEL << BOLD << pad(row[0], 8) << RST
                            << WHT << pad(row[1], 22) << RST
                            << GRY << pad(row[2], 18) << RST
                            << GRN << pad(fmtRM(atof(row[3])), 10) << RST
                            << sc << fmt(s) << " kg" << RST;
                        bDataRow(r.str());
                    }
                    mysql_free_result(res);
                }
            }
            bBot();
            bPrompt("Product ID: ");string pid;cin >> pid;
            for (char& c : pid)c = toupper(c);
            char sID[50];mysql_real_escape_string(conn, sID, pid.c_str(), (unsigned long)pid.length());
            string pq = "SELECT product_name,price,stock_quantity FROM product WHERE product_id='" + string(sID) + "' AND is_active=1";
            if (mysql_query(conn, pq.c_str()) == 0) {
                MYSQL_RES* res = mysql_store_result(conn);
                if (res && mysql_num_rows(res) > 0) {
                    MYSQL_ROW row = mysql_fetch_row(res);
                    string pn = row[0];double pp = atof(row[1]), ps = atof(row[2]);
                    double ac = 0;for (auto& ci : cart)if (ci.id == pid)ac += ci.qty;
                    cout << GRN << "\n  " << pn << RST << "  " << fmtRM(pp) << "/kg   Available: " << CYN << fmt(ps - ac) << " kg\n" << RST;
                    bPrompt("Quantity (kg): ");double qty;cin >> qty;
                    if (cin.fail() || qty <= 0) { cin.clear();cin.ignore(10000, '\n');msgERR("Invalid quantity."); }
                    else if (qty + ac > ps) { msgERR("Not enough stock. Available: " + fmt(ps - ac) + " kg"); }
                    else {
                        double sub = round(pp * qty * 100) / 100.0;
                        cart.push_back({ pid,pn,pp,qty,sub });
                        total = round((total + sub) * 100) / 100.0;
                        msgOK(pn + " x " + fmt(qty) + "kg added.  Subtotal: " + fmtRM(sub));
                    }
                }
                else msgERR("Product not found.");
                if (res)mysql_free_result(res);
            }
            smartPause();
        }
        // -- REMOVE -----------------------------------------------
        else if (cho == "2") {
            if (cart.empty()) { msgERR("Cart is empty.");smartPause();continue; }
            bPrompt("Item number to remove: ");int n;cin >> n;
            if (cin.fail() || n<1 || n>(int)cart.size()) { cin.clear();cin.ignore(10000, '\n');msgERR("Invalid."); }
            else {
                cout << YEL << "\n  Removed: " << cart[n - 1].name << RST << "\n";
                total = round((total - cart[n - 1].sub) * 100) / 100.0;
                cart.erase(cart.begin() + n - 1);
            }
            smartPause();
        }
        // -- EDIT QTY ---------------------------------------------
        else if (cho == "3") {
            if (cart.empty()) { msgERR("Cart is empty.");smartPause();continue; }
            bPrompt("Item number to edit: ");int n;cin >> n;
            if (cin.fail() || n<1 || n>(int)cart.size()) { cin.clear();cin.ignore(10000, '\n');msgERR("Invalid.");smartPause();continue; }
            CartItem& it = cart[n - 1];
            char sID[50];mysql_real_escape_string(conn, sID, it.id.c_str(), (unsigned long)it.id.length());
            double avail = 9999;
            if (mysql_query(conn, ("SELECT stock_quantity FROM product WHERE product_id='" + string(sID) + "'").c_str()) == 0) {
                MYSQL_RES* res = mysql_store_result(conn);
                if (res && mysql_num_rows(res) > 0) { MYSQL_ROW row = mysql_fetch_row(res);avail = atof(row[0]); }
                if (res)mysql_free_result(res);
            }
            cout << "\n  " << it.name << "   Current: " << CYN << fmt(it.qty) << " kg" << RST << "   Max: " << GRN << fmt(avail) << " kg\n" << RST;
            bPrompt("New quantity (kg): ");double nq;cin >> nq;
            if (cin.fail() || nq <= 0 || nq > avail) { cin.clear();cin.ignore(10000, '\n');msgERR("Invalid quantity."); }
            else {
                total = round((total - it.sub) * 100) / 100.0;
                it.qty = nq;it.sub = round(it.price * nq * 100) / 100.0;
                total = round((total + it.sub) * 100) / 100.0;
                msgOK("Updated " + it.name + " to " + fmt(nq) + " kg.  New subtotal: " + fmtRM(it.sub));
            }
            smartPause();
        }
        // -- CHECKOUT ---------------------------------------------
        else if (cho == "4") {
            if (cart.empty()) { msgERR("Cart is empty.");smartPause();continue; }
            double received;
            cout << "\n" << BOLD << "  Grand Total: " << GRN << BOLD << fmtRM(total) << RST << "\n\n";
            while (true) {
                bPrompt("Amount received (RM): ");cin >> received;
                if (cin.fail() || received < total) { cin.clear();cin.ignore(10000, '\n');msgERR("Insufficient. Minimum: " + fmtRM(total)); }
                else break;
            }
            double change = round((received - total) * 100) / 100.0;

            mysql_query(conn, "START TRANSACTION");
            string iq = "INSERT INTO sales(SalesDate,TotalAmount,AmountReceived,ChangeDue,UserID) VALUES(NOW(),"
                + fmt(total) + "," + fmt(received) + "," + fmt(change) + "," + to_string(loggedInUserID) + ")";
            if (mysql_query(conn, iq.c_str()) != 0) { msgSYS(mysql_error(conn));mysql_query(conn, "ROLLBACK");smartPause();return; }
            int sid = (int)mysql_insert_id(conn);bool ok = true;
            for (const auto& it : cart) {
                char sID[50];mysql_real_escape_string(conn, sID, it.id.c_str(), (unsigned long)it.id.length());
                string dq = "INSERT INTO sales_detail(SalesID,ProductID,Quantity,UnitPrice,Subtotal) VALUES("
                    + to_string(sid) + ",'" + string(sID) + "'," + fmt(it.qty) + "," + fmt(it.price) + "," + fmt(it.sub) + ")";
                if (mysql_query(conn, dq.c_str()) != 0) { ok = false;msgSYS(mysql_error(conn));break; }
                if (mysql_query(conn, ("UPDATE product SET stock_quantity=stock_quantity-" + fmt(it.qty) + " WHERE product_id='" + string(sID) + "'").c_str()) != 0) {
                    ok = false;
                    msgSYS(string("Stock deduction failed: ") + mysql_error(conn));
                    break;
                }
            }
            if (!ok) { mysql_query(conn, "ROLLBACK");msgERR("Transaction failed. Rolled back.");smartPause();return; }
            mysql_query(conn, "COMMIT");

            // Receipt
            system("cls");cout << "\n";
            bTop(GRN);bLine("OFFICIAL RECEIPT", GRN, GRN);bMid(GRN);
            string receiptDateTime = nowDateTime();
            ostringstream ri, ri2;
            ri << " Receipt #" << sid << "   Cashier: " << loggedInUserName;
            bDataRow(ri.str());
            ri2 << " Date & Time: " << receiptDateTime;
            bDataRow(ri2.str());
            bThin(GRN);
            ostringstream rh;
            rh << " " << CYN << pad("Item", 22) << RST << CYN << pad("Qty(kg)", 10) << RST << CYN << pad("Price/kg", 12) << RST << CYN << "Subtotal(RM)" << RST;
            bDataRow(rh.str());bThin(GRN);
            for (const auto& it : cart) {
                ostringstream r;
                r << " " << WHT << pad(it.name.substr(0, 21), 22) << RST
                    << CYN << pad(fmt(it.qty), 10) << RST
                    << "RM " << pad(fmt(it.price), 9)
                    << GRN << BOLD << fmt(it.sub) << RST;
                bDataRow(r.str());
            }
            bMid(GRN);
            ostringstream t1, t2, t3;
            t1 << " " << BOLD << "TOTAL         : " << GRN << BOLD << fmtRM(total) << RST;    bDataRow(t1.str());
            t2 << " " << BOLD << "CASH RECEIVED : " << WHT << BOLD << fmtRM(received) << RST; bDataRow(t2.str());
            t3 << " " << BOLD << "CHANGE DUE    : " << YEL << BOLD << fmtRM(change) << RST;   bDataRow(t3.str());
            bMid(GRN);
            bLine("Thank you!  Terima kasih!  Come again!", GRN, YEL);
            bBot(GRN);
            smartPause();return;
        }
        // -- CANCEL -----------------------------------------------
        else if (cho == "0") {
            if (!cart.empty()) { cout << RED << "\n  Cancel & clear cart? (Y/N): " << RST;char c;cin >> c;if (c != 'Y' && c != 'y')continue; }
            msgINF("Transaction cancelled.");smartPause();return;
        }
        else { msgERR("Invalid choice.");smartPause(); }
    }
}