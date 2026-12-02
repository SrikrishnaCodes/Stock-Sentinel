#include <stdbool.h>
#include <stdio.h>
#include <time.h>

#include "inventory.h"
#include "menu.h"
#include "stock.h"

void stockMenu(Inventory *inv) {
    int choice;

    do {
        printf(BLUE "\n=========== STOCK MANAGEMENT ===========" RESET "\n");
        printf("1. Record Sale\n");
        printf("2. View Sales History\n");
        printf("3. Back to Main Menu\n");

        choice = get_choice(3);

        switch (choice) {
            case 1:
                recordSale(inv);
                break;
            case 2:
                viewSalesHistory(inv);
                break;
        }

    } while (choice != 3);

    printf(YELLOW "[INFO] Returning to Main Menu..." RESET "\n");
}

void viewSalesHistory(const Inventory *inv) {
    printf(BLUE "\n=========== SALES HISTORY ===========" RESET "\n");

    if (!inv->salesHistoryReady) {
        printf(RED "[ERROR] Sales history is unavailable." RESET "\n");
        return;
    }
    if (inv->salesHistoryCount == 0) {
        printf(YELLOW "[INFO] No sales have been recorded." RESET "\n");
        return;
    }

    for (int i = inv->salesHistoryCount - 1; i >= 0; i--) {
        const SaleRecord *sale = &inv->salesHistory[i];
        printf("------------------------------------------\n");
        printf("Date: %02d/%02d/%04d %02d:%02d\n",
               sale->day, sale->month, sale->year, sale->hour, sale->minute);
        printf("Product: %s (ID: %d)\n", sale->productName, sale->productId);
        printf("Quantity Sold: %d\n", sale->quantity);
        printf("Sale Total: %.2f\n", sale->total);
    }
    printf("------------------------------------------\n");
}

static bool isBatchExpired(const Batch *batch, int year, int month, int day) {
    if (batch->year != year)
        return batch->year < year;
    if (batch->month != month)
        return batch->month < month;
    return batch->day < day;
}

void viewLowStockAlerts(Inventory *inv) {
    printf(BLUE "\n=========== LOW-STOCK ALERTS ===========" RESET "\n");

    if (inv->productCount == 0) {
        printf(YELLOW "[INFO] No products available in the inventory." RESET "\n");
        return;
    }

    time_t now = time(NULL);
    struct tm *today = localtime(&now);
    if (today == NULL) {
        printf(RED "[ERROR] Unable to determine the current date." RESET "\n");
        return;
    }

    int todayYear = today->tm_year + 1900;
    int todayMonth = today->tm_mon + 1;
    int todayDay = today->tm_mday;
    int alertCount = 0;

    for (int i = 0; i < inv->productCount; i++) {
        const Product *product = &inv->products[i];
        long long availableQuantity = 0;

        for (int j = 0; j < inv->batchCount; j++) {
            const Batch *batch = &inv->batches[j];
            if (batch->productId == product->id && batch->quantity > 0 &&
                !isBatchExpired(batch, todayYear, todayMonth, todayDay)) {
                availableQuantity += batch->quantity;
            }
        }

        if (availableQuantity < product->minStockLevel) {
            printf("------------------------------------------\n");
            printf(YELLOW "[ALERT] %s (Product ID: %d)" RESET "\n", product->name, product->id);
            printf("Available Stock: %lld\n", availableQuantity);
            printf("Minimum Stock Level: %d\n", product->minStockLevel);
            alertCount++;
        }
    }

    if (alertCount == 0) {
        printf(GREEN "[INFO] No products are below their minimum stock level." RESET "\n");
    }
}

static bool expiresBefore(const Batch *first, const Batch *second) {
    if (first->year != second->year)
        return first->year < second->year;
    if (first->month != second->month)
        return first->month < second->month;
    return first->day < second->day;
}

void recordSale(Inventory *inv) {
    printf(BLUE "\n=========== RECORD SALE ===========" RESET "\n");

    if (!inv->salesHistoryReady) {
        printf(RED "[ERROR] Sales history is unavailable; sale was not recorded." RESET "\n");
        return;
    }
    if (inv->salesHistoryCount >= MAX_SALES_HISTORY) {
        printf(RED "[ERROR] Sales history is full; sale was not recorded." RESET "\n");
        return;
    }
    if (inv->productCount == 0) {
        printf(YELLOW "[INFO] No products available in the inventory." RESET "\n");
        return;
    }

    int productId;
    printf("Enter Product ID: ");
    productId = get_int();

    if (productId <= 0) {
        printf(RED "[ERROR] Product ID must be a positive number." RESET "\n");
        return;
    }

    const Product *product = NULL;
    for (int i = 0; i < inv->productCount; i++) {
        if (inv->products[i].id == productId) {
            product = &inv->products[i];
            break;
        }
    }

    if (product == NULL) {
        printf(RED "[ERROR] Product with ID %d not found." RESET "\n", productId);
        return;
    }

    int quantity;
    printf("Enter Quantity Sold: ");
    quantity = get_int();

    if (quantity <= 0) {
        printf(RED "[ERROR] Sale quantity must be greater than 0." RESET "\n");
        return;
    }

    time_t now = time(NULL);
    struct tm *today = localtime(&now);
    if (today == NULL) {
        printf(RED "[ERROR] Unable to determine the current date." RESET "\n");
        return;
    }

    int todayYear = today->tm_year + 1900;
    int todayMonth = today->tm_mon + 1;
    int todayDay = today->tm_mday;
    long long availableQuantity = 0;

    for (int i = 0; i < inv->batchCount; i++) {
        Batch *batch = &inv->batches[i];
        if (batch->productId == productId && batch->quantity > 0 &&
            !isBatchExpired(batch, todayYear, todayMonth, todayDay)) {
            availableQuantity += batch->quantity;
        }
    }

    if (availableQuantity < quantity) {
        printf(RED "[ERROR] Insufficient unexpired stock. Available: %lld." RESET "\n", availableQuantity);
        return;
    }

    int remainingQuantity = quantity;
    while (remainingQuantity > 0) {
        int nextBatchIndex = -1;

        for (int i = 0; i < inv->batchCount; i++) {
            Batch *batch = &inv->batches[i];
            if (batch->productId != productId || batch->quantity <= 0 ||
                isBatchExpired(batch, todayYear, todayMonth, todayDay))
                continue;
            if (nextBatchIndex == -1 || expiresBefore(batch, &inv->batches[nextBatchIndex])) 
                nextBatchIndex = i;
        }

        Batch *batch = &inv->batches[nextBatchIndex];
        int deductedQuantity = batch->quantity < remainingQuantity ? batch->quantity : remainingQuantity;
        batch->quantity -= deductedQuantity;
        remainingQuantity -= deductedQuantity;

        printf(YELLOW "[INFO] Batch %d: deducted %d unit(s)." RESET "\n", batch->batchId, deductedQuantity);
    }

    float total = quantity * product->sellingPrice;
    SaleRecord *sale = &inv->salesHistory[inv->salesHistoryCount++];
    sale->year = todayYear;
    sale->month = todayMonth;
    sale->day = todayDay;
    sale->hour = today->tm_hour;
    sale->minute = today->tm_min;
    sale->productId = product->id;
    snprintf(sale->productName, sizeof(sale->productName), "%s", product->name);
    sale->quantity = quantity;
    sale->total = total;

    printf(GREEN "[SUCCESS] Sale recorded: %d unit(s) of %s." RESET "\n", quantity, product->name);
    printf("Sale total: %.2f\n", total);
}