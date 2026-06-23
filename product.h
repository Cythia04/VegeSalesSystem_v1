#ifndef PRODUCT_H
#define PRODUCT_H
#include <mysql.h>
extern MYSQL* conn;
void addProduct();
void viewCurrentProduct();
void searchProduct();
void editProduct();
void deleteProduct();
void updateStock();
void productMenu();
#endif