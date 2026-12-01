#ifndef EXPIRY_H
#define EXPIRY_H

#include "inventory.h"

void expiryMenu(Inventory *inv);
void viewExpiredBatches(Inventory *inv);
void viewExpiringSoon(Inventory *inv, int daysThreshold);
void viewExpiringCustom(Inventory *inv);
void viewExpirySummary(Inventory *inv);
void removeExpiredBatches(Inventory *inv);

#endif