#pragma warning(disable:4996)
#pragma warning(disable:4566)
#include "product.h"
#include "color.h"
#include <iostream>
#include <string>
#include <iomanip>
#include <sstream>
#include <cctype>
using namespace std;

// -- helpers -------------------------------------------------------
string genID() {
    string id = "V0001";
    if (mysql_query(conn, "SELECT product_id FROM product ORDER BY product_id DESC LIMIT 1") == 0) {
        MYSQL_RES* r = mysql_store_result(conn);
        if (r && mysql_num_rows(r) > 0) {
            MYSQL_ROW row = mysql_fetch_row(r);
            int n = stoi(string(row[0]).substr(1)) + 1;
            ostringstream o; o << "V" << setfill('0') << setw(4) << n; id = o.str();
        }
        if (r)mysql_free_result(r);
    }
    return id;
}

string pickCategory() {
    while (true) {
        system("cls"); cout << "\n";
        bTop(); bLine("SELECT CATEGORY"); bMid();
        bOpt("1", "Leafy Vegetables    (Kangkung, Bayam, Kobis)");
        bOpt("2", "Root & Tuber        (Carrot, Potato, Ginger)");
        bOpt("3", "Fruit Vegetables    (Tomato, Chili, Brinjal)");
        bOpt("4", "Flower Vegetables   (Broccoli, Cauliflower)");
        bOpt("5", "Mushrooms           (Enoki, Oyster, Shiitake)");
        bOpt("6", "Others              (Tauge, Celery, etc.)");
        bBot();
        bPrompt("Category (1-6): "); int c; cin >> c;
        if (cin.fail()) { cin.clear(); cin.ignore(10000, '\n'); continue; }
        switch (c) {
        case 1:return"Leafy Vegetables"; case 2:return"Root & Tuber";
        case 3:return"Fruit Vegetables"; case 4:return"Flower Vegetables";
        case 5:return"Mushrooms";       case 6:return"Others";
        default:msgERR("Invalid choice.");
        }
    }
}

void showProdTable(const string& q, const string& title) {
    system("cls"); cout << "\n";
    bTop(); bLine(title); bMid();
    ostringstream h;
    h << " " << YEL << BOLD << pad("ID", 8) << RST
        << WHT << BOLD << pad("Name", 22) << RST
        << GRY << pad("Category", 18) << RST
        << GRN << pad("Price/kg", 10) << RST
        << CYN << pad("Stock(kg)", 10) << RST
        << WHT << "Status";
    bDataRow(h.str());
    bThin();
    if (mysql_query(conn, q.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        if (res) {
            int n = 0; string cc = "";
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
                bDataRow(r.str()); n++;
            }
            if (!n) { ostringstream r; r << " " << GRY << "No products found." << RST; bDataRow(r.str()); }
            mysql_free_result(res);
        }
    }
    bBot();
}

// -- updateStock ---------------------------------------------------
void updateStock() {
    showProdTable("SELECT product_id,product_name,category,price,stock_quantity FROM product WHERE is_active=1 ORDER BY category,product_name", "STOCK MANAGEMENT");
    cout << GRY << "\n  Type '0' to cancel.\n" << RST;
    bPrompt("Product ID to update: "); string id; cin >> ws; getline(cin, id);
    if (id == "0")return;

    char sID[50]; mysql_real_escape_string(conn, sID, id.c_str(), (unsigned long)id.length());
    string cq = "SELECT product_name,stock_quantity FROM product WHERE product_id='" + string(sID) + "' AND is_active=1";
    if (mysql_query(conn, cq.c_str()) != 0) { msgSYS(mysql_error(conn)); smartPause(); return; }
    MYSQL_RES* res = mysql_store_result(conn);
    if (!res || mysql_num_rows(res) == 0) { msgERR("Product not found."); if (res)mysql_free_result(res); smartPause(); return; }
    MYSQL_ROW row = mysql_fetch_row(res);
    string pn = row[0]; double cur = atof(row[1]); mysql_free_result(res);

    cout << "\n";
    bTop(); bLine("UPDATE STOCK: " + pn); bMid();
    ostringstream ci;
    ci << " Current stock: " << GRN << BOLD << fmt(cur) << " kg" << RST;
    bDataRow(ci.str());
    bThin();
    bOpt("1", "Add stock     -  delivery / restock");
    bOpt("2", "Set stock     -  manual correction");
    bOpt("3", "Deduct stock  -  adjustment / loss");
    bBot();
    bPrompt("Choice (1-3): "); int t; cin >> t;
    if (cin.fail() || t < 1 || t>3) { cin.clear(); cin.ignore(10000, '\n'); msgERR("Invalid."); smartPause(); return; }

    bPrompt("Quantity (kg): "); double amt; cin >> amt;
    if (cin.fail() || amt <= 0) { cin.clear(); cin.ignore(10000, '\n'); msgERR("Invalid quantity."); smartPause(); return; }
    if (t == 3 && amt > cur) { msgERR("Cannot deduct more than current stock (" + fmt(cur) + " kg)."); smartPause(); return; }

    string uq, act;
    if (t == 1) { uq = "UPDATE product SET stock_quantity=stock_quantity+" + fmt(amt) + " WHERE product_id='" + string(sID) + "'"; act = "Added " + fmt(amt) + " kg to " + pn; }
    else if (t == 2) { uq = "UPDATE product SET stock_quantity=" + fmt(amt) + " WHERE product_id='" + string(sID) + "'"; act = "Set " + pn + " stock to " + fmt(amt) + " kg"; }
    else { uq = "UPDATE product SET stock_quantity=stock_quantity-" + fmt(amt) + " WHERE product_id='" + string(sID) + "'"; act = "Deducted " + fmt(amt) + " kg from " + pn; }

    if (mysql_query(conn, uq.c_str()) == 0)msgOK(act);
    else msgSYS(mysql_error(conn));
    smartPause();
}

// -- Add -----------------------------------------------------------
void addProduct() {
    char more;
    do {
        system("cls"); cout << "\n";
        string id = genID();
        bTop(GRN); bLine("ADD NEW VEGETABLE", GRN, GRN); bMid(GRN);
        ostringstream ai; ai << " Auto-assigned ID: " << YEL << BOLD << id << RST;
        bDataRow(ai.str()); bBot(GRN);

        string name; bool valid;
        do {
            valid = true;
            bPrompt("Vegetable Name  : "); cin >> ws; getline(cin, name);
            for (char c : name)if (isdigit(c)) { valid = false; break; }
            if (!valid)msgERR("Name cannot contain numbers.");
            else if (name.empty()) { valid = false; msgERR("Name cannot be empty."); }
        } while (!valid);

        string cat = pickCategory();
        double price, cost, stock;
        bPrompt("Cost price/kg (RM): "); cin >> cost;
        if (cin.fail() || cost < 0) { cin.clear(); cin.ignore(10000, '\n'); msgERR("Invalid cost."); smartPause(); continue; }
        bPrompt("Sell price/kg (RM): "); cin >> price;
        if (cin.fail() || price <= 0) { cin.clear(); cin.ignore(10000, '\n'); msgERR("Invalid price."); smartPause(); continue; }
        bPrompt("Initial stock (kg): "); cin >> stock;
        if (cin.fail() || stock < 0) { cin.clear(); cin.ignore(10000, '\n'); msgERR("Invalid stock."); smartPause(); continue; }

        char sn[200], sc[100];
        mysql_real_escape_string(conn, sn, name.c_str(), (unsigned long)name.length());
        mysql_real_escape_string(conn, sc, cat.c_str(), (unsigned long)cat.length());
        string q = "INSERT INTO product(product_id,product_name,price,cost_price,stock_quantity,category) VALUES('"
            + id + "','" + string(sn) + "'," + fmt(price) + "," + fmt(cost) + "," + fmt(stock) + ",'" + string(sc) + "')";
        if (mysql_query(conn, q.c_str()))msgSYS(mysql_error(conn));
        else msgOK(name + " (" + id + ") added!  Price: " + fmtRM(price) + "/kg   Stock: " + fmt(stock) + " kg");

        cout << YEL << "\n  Add another? (Y/N): " << RST; cin >> more;
    } while (more == 'Y' || more == 'y');
}

void viewCurrentProduct() {
    showProdTable("SELECT product_id,product_name,category,price,stock_quantity FROM product WHERE is_active=1 ORDER BY category,product_name", "VEGETABLE INVENTORY");
    smartPause();
}

void searchProduct() {
    system("cls"); cout << "\n";
    bTop(); bLine("SEARCH PRODUCT"); bBot();
    bPrompt("Search (ID / Name / Category): ");
    string s; cin >> ws; getline(cin, s);
    char ss[400]; mysql_real_escape_string(conn, ss, s.c_str(), (unsigned long)s.length());
    showProdTable("SELECT product_id,product_name,category,price,stock_quantity FROM product WHERE is_active=1 AND (product_id LIKE '%" + string(ss) + "%' OR product_name LIKE '%" + string(ss) + "%' OR category LIKE '%" + string(ss) + "%')", "SEARCH: " + s);
    smartPause();
}

void editProduct() {
    showProdTable("SELECT product_id,product_name,category,price,stock_quantity FROM product WHERE is_active=1 ORDER BY product_id", "EDIT PRODUCT");
    cout << GRY << "\n  Type '0' to cancel.\n" << RST;
    bPrompt("Product ID: "); string id; cin >> ws; getline(cin, id);
    if (id == "0")return;

    char sID[50]; mysql_real_escape_string(conn, sID, id.c_str(), (unsigned long)id.length());
    string cq = "SELECT product_name,category,price FROM product WHERE product_id='" + string(sID) + "' AND is_active=1";
    if (mysql_query(conn, cq.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        if (!res || mysql_num_rows(res) == 0) { msgERR("Product not found."); if (res)mysql_free_result(res); smartPause(); return; }
        MYSQL_ROW row = mysql_fetch_row(res);
        cout << GRN << "\n  Current: " << RST << BOLD << row[0] << RST << "  |  " << row[1] << "  |  " << fmtRM(atof(row[2])) << "/kg\n\n";
        mysql_free_result(res);
    }

    bPrompt("New name (Enter to skip)     : "); string nn; cin >> ws; getline(cin, nn);
    string nc = "";
    cout << YEL << "  Change category? (Y/N): " << RST; char cc; cin >> cc;
    if (cc == 'Y' || cc == 'y')nc = pickCategory();
    double np = 0;
    bPrompt("New price (0 to skip)        : "); cin >> np;
    if (cin.fail()) { cin.clear(); cin.ignore(10000, '\n'); np = 0; }

    string sets = "";
    if (!nn.empty()) { char sn[200]; mysql_real_escape_string(conn, sn, nn.c_str(), (unsigned long)nn.length()); sets += "product_name='" + string(sn) + "'"; }
    if (!nc.empty()) { char sc2[100]; mysql_real_escape_string(conn, sc2, nc.c_str(), (unsigned long)nc.length()); if (!sets.empty())sets += ","; sets += "category='" + string(sc2) + "'"; }
    if (np > 0) { if (!sets.empty())sets += ","; sets += "price=" + fmt(np); }
    if (sets.empty()) { msgINF("No changes made."); smartPause(); return; }

    if (mysql_query(conn, ("UPDATE product SET " + sets + " WHERE product_id='" + string(sID) + "' AND is_active=1").c_str()) == 0)
        msgOK("Product " + id + " updated!");
    else msgSYS(mysql_error(conn));
    smartPause();
}

void deleteProduct() {
    showProdTable("SELECT product_id,product_name,category,price,stock_quantity FROM product WHERE is_active=1 ORDER BY product_id", "DELETE PRODUCT");
    cout << GRY << "\n  Type '0' to cancel.\n" << RST;
    bPrompt("Product ID to delete: "); string id; cin >> ws; getline(cin, id);
    if (id == "0")return;
    cout << RED << "\n  Confirm delete '" << id << "'? (Y/N): " << RST; char c; cin >> c;
    if (c != 'Y' && c != 'y') { msgINF("Cancelled."); smartPause(); return; }
    char sID[50]; mysql_real_escape_string(conn, sID, id.c_str(), (unsigned long)id.length());
    if (mysql_query(conn, ("UPDATE product SET is_active=0 WHERE product_id='" + string(sID) + "'").c_str()) == 0) {
        if (mysql_affected_rows(conn) > 0)msgOK("Product " + id + " archived.");
        else msgERR("Product not found.");
    }
    else msgSYS(mysql_error(conn));
    smartPause();
}

void productMenu() {
    int ch = -1;
    while (ch != 0) {
        system("cls"); cout << "\n";
        bTop(); bLine("PRODUCT MANAGEMENT"); bMid();
        bOpt("1", "Add New Vegetable");
        bOpt("2", "View All Products (grouped by category)");
        bOpt("3", "Search Product");
        bOpt("4", "Edit Product");
        bOpt("5", "Delete Product");
        bBlank();
        bOpt("0", "Back to Main Menu");
        bBot();
        bPrompt("Select: "); cin >> ch;
        if (cin.fail()) { cin.clear(); cin.ignore(10000, '\n'); ch = -1; }
        switch (ch) {
        case 1:addProduct(); break;
        case 2:viewCurrentProduct(); break;
        case 3:searchProduct(); break;
        case 4:editProduct(); break;
        case 5:deleteProduct(); break;
        case 0:break;
        default:msgERR("Invalid."); smartPause();
        }
    }
}