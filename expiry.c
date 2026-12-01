#include <stdbool.h>
#include <stdio.h>
#include <time.h>

#include "inventory.h"
#include "menu.h"
#include "expiry.h"

#define DEFAULT_EXPIRY_ALERT_DAYS 7

static int daysUntilExpiry(int day, int month, int year);
static float getProductPurchasePrice(const Inventory *inv, int productId);
static void printBatchAlert(const Inventory *inv, const Batch *batch, int daysLeft);

void expiryMenu(Inventory *inv) {
    int choice;

    do {
        printf(BLUE "\n=========== EXPIRY ALERTS ===========" RESET "\n");
        printf("1. View Expired Batches\n");
        printf("2. View Batches Expiring Soon (Within %d Days)\n", DEFAULT_EXPIRY_ALERT_DAYS);
        printf("3. View Batches Expiring Within Custom Days\n");
        printf("4. View Expiry Summary\n");
        printf("5. Remove All Expired Batches\n");
        printf("6. Back to Main Menu\n");

        choice = get_choice(6);

        switch (choice) {
            case 1:
                viewExpiredBatches(inv);
                break;
            case 2:
                viewExpiringSoon(inv, DEFAULT_EXPIRY_ALERT_DAYS);
                break;
            case 3:
                viewExpiringCustom(inv);
                break;
            case 4:
                viewExpirySummary(inv);
                break;
            case 5:
                removeExpiredBatches(inv);
                break;
        }

    } while (choice != 6);

    printf(YELLOW "[INFO] Returning to Main Menu..." RESET "\n");
}

void viewExpiredBatches(Inventory *inv) {
    printf(BLUE "\n=========== EXPIRED BATCHES ===========" RESET "\n");

    if (inv->batchCount == 0) {
        printf(YELLOW "[INFO] No batches available in the inventory." RESET "\n");
        return;
    }

    int expiredCount = 0;
    float totalLoss = 0.0;

    for (int i = 0; i < inv->batchCount; i++) {
        int daysLeft = daysUntilExpiry(inv->batches[i].day, inv->batches[i].month, inv->batches[i].year);
        if (daysLeft < 0) {
            printBatchAlert(inv, &inv->batches[i], daysLeft);
            totalLoss += inv->batches[i].quantity * getProductPurchasePrice(inv, inv->batches[i].productId);
            expiredCount++;
        }
    }

    if (expiredCount == 0) {
        printf(GREEN "[INFO] No expired batches found!" RESET "\n");
    } 
    else {
        printf("------------------------------------------\n");
        printf(RED "[ALERT] Total Expired Batches: %d" RESET "\n", expiredCount);
        printf(RED "[ALERT] Estimated Stock Loss (Purchase Value): %.2f" RESET "\n", totalLoss);
    }
}

void viewExpiringSoon(Inventory *inv, int daysThreshold) {
    printf(BLUE "\n=========== EXPIRING WITHIN %d DAY(S) ===========" RESET "\n", daysThreshold);

    if (inv->batchCount == 0) {
        printf(YELLOW "[INFO] No batches available in the inventory." RESET "\n");
        return;
    }

    int soonCount = 0;

    for (int i = 0; i < inv->batchCount; i++) {
        int daysLeft = daysUntilExpiry(inv->batches[i].day, inv->batches[i].month, inv->batches[i].year);
        if (daysLeft >= 0 && daysLeft <= daysThreshold) {
            printBatchAlert(inv, &inv->batches[i], daysLeft);
            soonCount++;
        }
    }

    if (soonCount == 0) {
        printf(GREEN "[INFO] No batches expiring within the next %d day(s)." RESET "\n", daysThreshold);
    } 
    else {
        printf("------------------------------------------\n");
        printf(YELLOW "[ALERT] Total Batches Expiring Soon: %d" RESET "\n", soonCount);
    }
}

void viewExpiringCustom(Inventory *inv) {
    printf(BLUE "\n=========== CUSTOM EXPIRY CHECK ===========" RESET "\n");

    if (inv->batchCount == 0) {
        printf(YELLOW "[INFO] No batches available in the inventory." RESET "\n");
        return;
    }

    int daysThreshold;
    while (true) {
        printf("Enter number of days to check ahead: ");
        daysThreshold = get_int();

        if (daysThreshold < 0) {
            printf(RED "[ERROR] Number of days cannot be negative." RESET "\n");
            printf("------------------------------------------\n");
        } 
        else
            break;
    }

    viewExpiringSoon(inv, daysThreshold);
}

void viewExpirySummary(Inventory *inv) {
    printf(BLUE "\n=========== EXPIRY SUMMARY ===========" RESET "\n");

    if (inv->batchCount == 0) {
        printf(YELLOW "[INFO] No batches available in the inventory." RESET "\n");
        return;
    }

    int expiredCount = 0;
    int expiringSoonCount = 0;
    int safeCount = 0;
    float expiredValue = 0.0f;
    float atRiskValue = 0.0f;

    for (int i = 0; i < inv->batchCount; i++) {
        int daysLeft = daysUntilExpiry(inv->batches[i].day, inv->batches[i].month, inv->batches[i].year);
        float batchValue = inv->batches[i].quantity * getProductPurchasePrice(inv, inv->batches[i].productId);

        if (daysLeft < 0) {
            expiredCount++;
            expiredValue += batchValue;
        } else if (daysLeft <= DEFAULT_EXPIRY_ALERT_DAYS) {
            expiringSoonCount++;
            atRiskValue += batchValue;
        } else {
            safeCount++;
        }
    }

    printf("------------------------------------------\n");
    printf("Total Batches Tracked: %d\n", inv->batchCount);
    printf(RED "Expired Batches: %d (Value: %.2f)" RESET "\n", expiredCount, expiredValue);
    printf(YELLOW "Expiring Within %d Days: %d (Value: %.2f)" RESET "\n", DEFAULT_EXPIRY_ALERT_DAYS, expiringSoonCount, atRiskValue);
        printf(GREEN "Safe Batches (> %d Days): %d" RESET "\n", DEFAULT_EXPIRY_ALERT_DAYS, safeCount);
    printf("------------------------------------------\n");
}

void removeExpiredBatches(Inventory *inv) {
    printf(BLUE "\n=========== REMOVE EXPIRED BATCHES ===========" RESET "\n");

    if (inv->batchCount == 0) {
        printf(YELLOW "[INFO] No batches available in the inventory." RESET "\n");
        return;
    }

    int expiredCount = 0;
    for (int i = 0; i < inv->batchCount; i++) {
        if (daysUntilExpiry(inv->batches[i].day, inv->batches[i].month, inv->batches[i].year) < 0) {
            expiredCount++;
        }
    }

    if (expiredCount == 0) {
        printf(GREEN "[INFO] No expired batches to remove." RESET "\n");
        return;
    }

    printf(YELLOW "[INFO] Found %d expired batch(es)." RESET "\n", expiredCount);
    printf("Are you sure you want to delete all expired batches?\n");
    printf("1. Yes\n");
    printf("2. No\n");

    if (get_choice(2) != 1) {
        printf(YELLOW "[INFO] Removal cancelled." RESET "\n");
        return;
    }

    int writeIndex = 0;
    for (int i = 0; i < inv->batchCount; i++) {
        if (daysUntilExpiry(inv->batches[i].day, inv->batches[i].month, inv->batches[i].year) >= 0) {
            inv->batches[writeIndex++] = inv->batches[i];
        }
    }

    int removed = inv->batchCount - writeIndex;
    inv->batchCount = writeIndex;

    printf(GREEN "[SUCCESS] Removed %d expired batch(es) successfully!" RESET "\n", removed);
}


// Helper functions.


// Returns the number of days from today until the given expiry date.
// Negative values mean already expired; 0 means expires today.
static int daysUntilExpiry(int day, int month, int year) {
    time_t now = time(NULL);
    struct tm *localNow = localtime(&now);

    struct tm todayTm = {0};
    todayTm.tm_year = localNow->tm_year;
    todayTm.tm_mon = localNow->tm_mon;
    todayTm.tm_mday = localNow->tm_mday;
    todayTm.tm_hour = 12;
    todayTm.tm_isdst = -1;

    struct tm expiryTm = {0};
    expiryTm.tm_year = year - 1900;
    expiryTm.tm_mon = month - 1;
    expiryTm.tm_mday = day;
    expiryTm.tm_hour = 12;
    expiryTm.tm_isdst = -1;

    time_t todayTime = mktime(&todayTm);
    time_t expiryTime = mktime(&expiryTm);

    double diffSeconds = difftime(expiryTime, todayTime);
    if (diffSeconds >= 0) {
        return (int)((diffSeconds + 43200.0) / 86400.0);
    } else {
        return (int)((diffSeconds - 43200.0) / 86400.0);
    }
}

static const char *getProductName(const Inventory *inv, int productId) {
    for (int i = 0; i < inv->productCount; i++) {
        if (inv->products[i].id == productId) {
            return inv->products[i].name;
        }
    }
    return "Unknown Product";
}

static float getProductPurchasePrice(const Inventory *inv, int productId) {
    for (int i = 0; i < inv->productCount; i++) {
        if (inv->products[i].id == productId) {
            return inv->products[i].purchasePrice;
        }
    }
    return 0.0f;
}

static void printBatchAlert(const Inventory *inv, const Batch *batch, int daysLeft) {
    printf("------------------------------------------\n");
    printf("Batch ID: %d\n", batch->batchId);
    printf("Product ID: %d (%s)\n", batch->productId, getProductName(inv, batch->productId));
    printf("Quantity: %d\n", batch->quantity);
    printf("Expiry Date: %02d/%02d/%04d\n", batch->day, batch->month, batch->year);

    if (daysLeft < 0) {
        printf(RED "Status: EXPIRED (%d day(s) ago)" RESET "\n", -daysLeft);
    } else if (daysLeft == 0) {
        printf(RED "Status: EXPIRES TODAY" RESET "\n");
    } else {
        printf(YELLOW "Status: Expires in %d day(s)" RESET "\n", daysLeft);
    }
}
