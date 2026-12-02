#ifndef STOCK_H
#define STOCK_H

#include "inventory.h"

void stockMenu(Inventory *inv);
void recordSale(Inventory *inv);
void viewLowStockAlerts(Inventory *inv);
void viewSalesHistory(const Inventory *inv);

#endif