#ifndef INVENTORY_H
#define INVENTORY_H

#define MAX_PRODUCTS 200
#define MAX_BATCHES 500
#define MAX_SALES_HISTORY 5000

typedef struct {
    int id;
    char name[50];
    char category[30];
    float purchasePrice;
    float sellingPrice;
    int minStockLevel;
} Product;

typedef struct {
    int batchId;
    int productId;
    int quantity;
    int day;
    int month;
    int year;
} Batch;

typedef struct {
    int year;
    int month;
    int day;
    int hour;
    int minute;
    int productId;
    char productName[50];
    int quantity;
    float total;
} SaleRecord;

typedef struct {
    Product products[MAX_PRODUCTS];
    Batch batches[MAX_BATCHES];
    SaleRecord salesHistory[MAX_SALES_HISTORY];

    int productCount;
    int batchCount;
    int salesHistoryCount;
    int salesHistoryReady;
} Inventory;

#endif
