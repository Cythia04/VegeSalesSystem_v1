#ifndef USER_H
#define USER_H
#include <mysql.h>
extern MYSQL* conn;
void addUser();
void viewUsers();
void editUser();
void deleteUser();
void userMenu();
#endif