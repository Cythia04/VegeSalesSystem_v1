#pragma warning(disable:4996)
#pragma warning(disable:4566)
#include "user.h"
#include "security.h"
#include "color.h"
#include <iostream>
#include <string>
#include <iomanip>
using namespace std;

void addUser() {
    system("cls"); cout << "\n";
    bTop(GRN); bLine("ADD NEW STAFF", GRN, GRN); bBot(GRN);
    string name, email, password, gender, contact;
    bPrompt("Full Name    : "); cin >> ws; getline(cin, name);
    bPrompt("Email        : "); getline(cin, email);
    bPrompt("Password     : "); getline(cin, password);
    bPrompt("Gender (M/F) : "); getline(cin, gender);
    bPrompt("Contact No   : "); getline(cin, contact);

    cout << "\n";
    bTop(); bLine("ASSIGN ROLE"); bMid();
    bOpt("1", "Admin       -  Full system access");
    bOpt("2", "Manager     -  View & reports only");
    bOpt("3", "Cashier     -  POS operations");
    bOpt("4", "Inventory   -  Stock & spoilage");
    bBot();
    bPrompt("Choice (1-4): "); int rc; cin >> rc;
    if (cin.fail()) { cin.clear(); cin.ignore(10000, '\n'); rc = 3; }
    string roles[] = { "","Admin","Manager","Cashier","Inventory" };
    string role = (rc >= 1 && rc <= 4) ? roles[rc] : "Cashier";

    char sn[200], se[200], sg[50], sc[50];
    mysql_real_escape_string(conn, sn, name.c_str(), (unsigned long)name.length());
    mysql_real_escape_string(conn, se, email.c_str(), (unsigned long)email.length());
    mysql_real_escape_string(conn, sg, gender.c_str(), (unsigned long)gender.length());
    mysql_real_escape_string(conn, sc, contact.c_str(), (unsigned long)contact.length());
    string q = "INSERT INTO users(Name,Email,PasswordHash,Gender,ContactNo,Role) VALUES('"
        + string(sn) + "','" + string(se) + "','" + SHA256::hash(password)
        + "','" + string(sg) + "','" + string(sc) + "','" + role + "')";
    if (mysql_query(conn, q.c_str()))msgSYS(mysql_error(conn));
    else msgOK(name + " added as " + role + "!");
    smartPause();
}

void viewUsers() {
    system("cls"); cout << "\n";
    bTop(); bLine("ALL STAFF ACCOUNTS"); bMid();
    ostringstream h;
    h << " " << YEL << BOLD << pad("ID", 5) << RST << WHT << BOLD << pad("Name", 20) << RST
        << GRY << pad("Email", 26) << RST << CYN << pad("Contact", 16) << RST << WHT << "Role";
    bDataRow(h.str()); bThin();
    string q = "SELECT UserID,Name,Email,ContactNo,Role,isActive FROM users ORDER BY Role,Name";
    if (mysql_query(conn, q.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        if (res) {
            string cr = "";
            while (MYSQL_ROW row = mysql_fetch_row(res)) {
                if (cr != string(row[4])) {
                    cr = row[4];
                    ostringstream sep; sep << " " << MAG << BOLD << "-- " << cr << " --" << RST;
                    bDataRow(sep.str());
                }
                string rc = string(row[4]) == "Admin" ? RED : string(row[4]) == "Manager" ? BLU : string(row[4]) == "Cashier" ? GRN : YEL;
                string act = string(row[5]) == "1" ? (string(GRN) + "Active" + RST) : (string(GRY) + "Inactive" + RST);
                ostringstream r;
                r << " " << YEL << BOLD << pad(row[0], 5) << RST
                    << WHT << pad(row[1], 20) << RST
                    << GRY << pad(row[2], 26) << RST
                    << CYN << pad(row[3], 16) << RST
                    << rc << BOLD << pad(row[4], 12) << RST << act;
                bDataRow(r.str());
            }
            mysql_free_result(res);
        }
    }
    bBot(); smartPause();
}

void editUser() {
    system("cls"); cout << "\n";
    bTop(); bLine("EDIT STAFF"); bBot();
    cout << GRY << "\n  Type '0' to cancel.\n" << RST;
    bPrompt("Staff ID: "); string id; cin >> ws; getline(cin, id);
    if (id == "0")return;

    char sID[20]; mysql_real_escape_string(conn, sID, id.c_str(), (unsigned long)id.length());
    string cq = "SELECT Name,Role,ContactNo FROM users WHERE UserID=" + string(sID);
    if (mysql_query(conn, cq.c_str()) == 0) {
        MYSQL_RES* res = mysql_store_result(conn);
        if (!res || mysql_num_rows(res) == 0) { msgERR("Staff not found."); if (res)mysql_free_result(res); smartPause(); return; }
        MYSQL_ROW row = mysql_fetch_row(res);
        cout << GRN << "\n  Current: " << RST << BOLD << row[0] << RST << "  Role: " << CYN << row[1] << RST << "  Contact: " << row[2] << "\n\n";
        mysql_free_result(res);
    }

    bTop(); bLine("WHAT TO EDIT?"); bMid();
    bOpt("1", "Change Role");
    bOpt("2", "Change Contact Number");
    bOpt("3", "Reset Password");
    bOpt("0", "Cancel");
    bBot();
    bPrompt("Choice: "); int c; cin >> c;

    if (c == 1) {
        bTop(); bLine("NEW ROLE"); bMid();
        bOpt("1", "Admin"); bOpt("2", "Manager"); bOpt("3", "Cashier"); bOpt("4", "Inventory");
        bBot();
        bPrompt("Role: "); int rc; cin >> rc;
        string roles[] = { "","Admin","Manager","Cashier","Inventory" };
        if (rc >= 1 && rc <= 4) {
            if (mysql_query(conn, ("UPDATE users SET Role='" + roles[rc] + "' WHERE UserID=" + string(sID)).c_str()) == 0)
                msgOK("Role updated to " + roles[rc] + ".");
            else msgSYS(mysql_error(conn));
        }
    }
    else if (c == 2) {
        bPrompt("New contact no: "); string nc; cin >> ws; getline(cin, nc);
        char sc[50]; mysql_real_escape_string(conn, sc, nc.c_str(), (unsigned long)nc.length());
        if (mysql_query(conn, ("UPDATE users SET ContactNo='" + string(sc) + "' WHERE UserID=" + string(sID)).c_str()) == 0)
            msgOK("Contact updated.");
        else msgSYS(mysql_error(conn));
    }
    else if (c == 3) {
        bPrompt("New password: "); string np; cin >> ws; getline(cin, np);
        if (mysql_query(conn, ("UPDATE users SET PasswordHash='" + SHA256::hash(np) + "' WHERE UserID=" + string(sID)).c_str()) == 0)
            msgOK("Password reset.");
        else msgSYS(mysql_error(conn));
    }
    smartPause();
}

void deleteUser() {
    system("cls"); cout << "\n";
    bTop(); bLine("DEACTIVATE STAFF"); bBot();
    cout << GRY << "\n  Type '0' to cancel.\n" << RST;
    bPrompt("Staff ID: "); string id; cin >> ws; getline(cin, id);
    if (id == "0")return;
    cout << RED << "\n  Confirm deactivate Staff ID " << id << "? (Y/N): " << RST;
    char c; cin >> c;
    if (c != 'Y' && c != 'y') { msgINF("Cancelled."); smartPause(); return; }
    char sID[20]; mysql_real_escape_string(conn, sID, id.c_str(), (unsigned long)id.length());
    if (mysql_query(conn, ("UPDATE users SET isActive=0 WHERE UserID=" + string(sID)).c_str()) == 0) {
        if (mysql_affected_rows(conn) > 0)msgOK("Staff ID " + id + " deactivated.");
        else msgERR("Staff not found.");
    }
    else msgSYS(mysql_error(conn));
    smartPause();
}

void userMenu() {
    int ch = -1;
    while (ch != 0) {
        system("cls"); cout << "\n";
        bTop(); bLine("USER MANAGEMENT"); bMid();
        bOpt("1", "Add New Staff");
        bOpt("2", "View All Staff");
        bOpt("3", "Edit Staff  (Role / Contact / Password)");
        bOpt("4", "Deactivate Staff");
        bBlank();
        bOpt("0", "Back");
        bBot();
        bPrompt("Select: "); cin >> ch;
        if (cin.fail()) { cin.clear(); cin.ignore(10000, '\n'); ch = -1; }
        switch (ch) {
        case 1:addUser(); break;
        case 2:viewUsers(); break;
        case 3:editUser(); break;
        case 4:deleteUser(); break;
        case 0:break;
        default:msgERR("Invalid."); smartPause();
        }
    }
}