#ifndef SPOILAGE_H
#define SPOILAGE_H
#include <mysql.h>
extern MYSQL* conn;
void recordSpoilage();
void viewSpoilageHistory();
void viewDailySpoilage();
void viewSpoilageByDateRange();
void spoilageMenu();
#endif