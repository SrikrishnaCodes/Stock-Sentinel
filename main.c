#include <stdbool.h>
#include <errno.h>
#include <stdio.h>

#include "inventory.h"
#include "menu.h"
#include "product.h"
#include "batch.h"
#include "expiry.h"
#include "stock.h"

int main(void){
    Inventory inventory = {0};
    Inventory *inv = &inventory;

    loadInventory(inv);

    int menu_option;

    do{
        printf("\n");
        printf("==========================================\n");
        printf(BLUE "              STOCK SENTINEL" RESET "\n");
        printf(BLUE "           SUPERMARKET INVENTORY" RESET "\n");
        printf(BLUE "        & EXPIRY MONITORING SYSTEM" RESET "\n");
        printf("==========================================\n");
        printf("1. Product Management\n");
        printf("2. Batch Management\n");
        printf("3. Expiry Alerts\n");
        printf("4. Stock Movement / Record Sales\n");
        printf("5. Low-Stock Alerts\n");
        printf("6. Save and Exit\n");

        menu_option = get_choice(6);

        switch (menu_option){
            case 1:
                productMenu(inv);
                break;
            case 2:
                batchMenu(inv);
                break;
            case 3:
                expiryMenu(inv);
                break;
            case 4:
                stockMenu(inv);
                break;
            case 5:
                viewLowStockAlerts(inv);
                break;
        }

    } while (menu_option != 6);

    saveInventory(inv);

    printf(GREEN "Thank You for using STOCK SENTINEL\n" RESET);
    printf("------------------------------------------\n");

    return 0;
}

// Gets integer input between 1 and n
int get_choice(int n){
    int choice = 0;

    // User input Validation Loop
    while (true) {
        printf("------------------------------------------\n");
        printf("Enter your Choice (1-%d): ", n);

        // Check if input is a valid integer
        if (scanf("%d", &choice) != 1) {
            printf(RED "[ERROR] Invalid Choice!\nPlease enter a number between 1 and %d" RESET "\n", n);

            // Clear invalid input buffer
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF);

            continue;
        }

        // Check for trailing characters (e.g. 5abc or 5 d)
        int next_char = getchar();
        if (next_char != '\n' && next_char != EOF) {
            while ((next_char = getchar()) != '\n' && next_char != EOF);

            printf(RED "[ERROR] Invalid Choice!\nPlease enter a number between 1 and %d" RESET "\n", n);
            continue;
        }

        // Validate integer range
        if (choice >= 1 && choice <= n) {
            printf(GREEN "[SUCCESS] You entered %d" RESET "\n", choice);
            printf("------------------------------------------\n");
            break;
        }
        else
            printf(RED "[ERROR] Invalid Choice!\nPlease enter a number between 1 and %d" RESET "\n", n);
    }

    return choice;
}

// only gets integer input without range validation
int get_int(void){
    int input = 0;

    // User input Validation Loop
    while (true) {
        if (scanf("%d", &input) != 1) {
            printf(RED "[ERROR] Invalid Input!\nPlease enter an Integer" RESET "\n");

            // Clear invalid input buffer
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF);

            continue;
        }

        // Check for trailing characters (e.g. 5abc or 5 d)
        int next_char = getchar();
        if (next_char != '\n' && next_char != EOF) {
            while ((next_char = getchar()) != '\n' && next_char != EOF);

            printf(RED "[ERROR] Invalid Input!\nPlease enter an Integer" RESET "\n");
            continue;
        }

        // if program reaches here, input is valid
        break;
    }

    return input;
}

// only gets float input without range validation
float get_float(void){
    float input = 0.0f;

    while (true) {
        if (scanf("%f", &input) != 1) {
            printf(RED "[ERROR] Invalid Input!\nPlease enter a number" RESET "\n");

            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF);

            continue;
        }

        int next_char = getchar();
        if (next_char != '\n' && next_char != EOF) {
            while ((next_char = getchar()) != '\n' && next_char != EOF);

            printf(RED "[ERROR] Invalid Input!\nPlease enter a number" RESET "\n");
            continue;
        }

        break;
    }

    return input;
}

void loadInventory(Inventory *inv){
    inv->salesHistoryCount = 0;
    inv->salesHistoryReady = 0;

    FILE *historyfile = fopen("movements.dat", "rb");
    if (historyfile == NULL) {
        if (errno == ENOENT)
            inv->salesHistoryReady = 1;
        else
            printf(RED "[ERROR] Unable to open movements.dat; sales are disabled." RESET "\n");
    } 
    else {
        int historyCount;
        bool historyValid = fread(&historyCount, sizeof(historyCount), 1, historyfile) == 1;
        if (historyValid && (historyCount < 0 || historyCount > MAX_SALES_HISTORY))
            historyValid = false;

        for (int i = 0; historyValid && i < historyCount; i++) {
            SaleRecord sale = {0};
            historyValid =
                fread(&sale.year, sizeof(sale.year), 1, historyfile) == 1 &&
                fread(&sale.month, sizeof(sale.month), 1, historyfile) == 1 &&
                fread(&sale.day, sizeof(sale.day), 1, historyfile) == 1 &&
                fread(&sale.hour, sizeof(sale.hour), 1, historyfile) == 1 &&
                fread(&sale.minute, sizeof(sale.minute), 1, historyfile) == 1 &&
                fread(&sale.productId, sizeof(sale.productId), 1, historyfile) == 1 &&
                fread(sale.productName, sizeof(sale.productName), 1, historyfile) == 1 &&
                fread(&sale.quantity, sizeof(sale.quantity), 1, historyfile) == 1 &&
                fread(&sale.total, sizeof(sale.total), 1, historyfile) == 1;

            if (historyValid && (sale.productId <= 0 || sale.quantity <= 0 || sale.total < 0.0f)) {
                historyValid = false;
            }
            if (historyValid) {
                sale.productName[sizeof(sale.productName) - 1] = '\0';
                inv->salesHistory[inv->salesHistoryCount++] = sale;
            }
        }

        fclose(historyfile);
        if (historyValid)
            inv->salesHistoryReady = 1;
        else {
            inv->salesHistoryCount = 0;
            printf(RED "[ERROR] Invalid movements.dat; sales are disabled." RESET "\n");
        }
    }

    FILE *prodfile = fopen("products.dat", "rb");
    FILE *batchfile = fopen("batches.dat", "rb");

    if (prodfile == NULL){
        printf(RED "[ERROR] Unable to open products.dat." RESET "\n");
        if (batchfile != NULL)
            fclose(batchfile);
        return;
    }
    if (batchfile == NULL){
        printf(RED "[ERROR] Unable to open batches.dat." RESET "\n");
        fclose(prodfile);
        return;
    }

    fread(&inv->productCount, sizeof(inv->productCount), 1, prodfile);
    fread(&inv->batchCount, sizeof(inv->batchCount), 1, batchfile);

    for(int i = 0; i < inv->productCount; i++){
        fread(&inv->products[i].id, sizeof(int), 1, prodfile);
        fread(inv->products[i].name, sizeof(inv->products[i].name), 1, prodfile);
        fread(inv->products[i].category, sizeof(inv->products[i].category), 1, prodfile);
        fread(&inv->products[i].purchasePrice, sizeof(float), 1, prodfile);
        fread(&inv->products[i].sellingPrice, sizeof(float), 1, prodfile);
        fread(&inv->products[i].minStockLevel, sizeof(int), 1, prodfile);
    }

    for(int i = 0; i < inv->batchCount; i++){
        fread(&inv->batches[i].batchId, sizeof(int), 1, batchfile);
        fread(&inv->batches[i].productId, sizeof(int), 1, batchfile);
        fread(&inv->batches[i].quantity, sizeof(int), 1, batchfile);
        fread(&inv->batches[i].day, sizeof(int), 1, batchfile);
        fread(&inv->batches[i].month, sizeof(int), 1, batchfile);
        fread(&inv->batches[i].year, sizeof(int), 1, batchfile);
    }

    fclose(prodfile);
    fclose(batchfile);
}

void saveInventory(Inventory *inv){
    FILE *prodfile = fopen("products.dat", "wb");
    FILE *batchfile = fopen("batches.dat", "wb");

    if (prodfile == NULL){
        printf(RED "[ERROR] Unable to open products.dat." RESET "\n");
        return;
    }
    if (batchfile == NULL){
        printf(RED "[ERROR] Unable to open batches.dat." RESET "\n");
        fclose(prodfile);
        return;
    }

    fwrite(&inv->productCount, sizeof(inv->productCount), 1, prodfile);
    fwrite(&inv->batchCount, sizeof(inv->batchCount), 1, batchfile);

    for(int i = 0; i < inv->productCount; i++){
        fwrite(&inv->products[i].id, sizeof(int), 1, prodfile);
        fwrite(inv->products[i].name, sizeof(inv->products[i].name), 1, prodfile);
        fwrite(inv->products[i].category, sizeof(inv->products[i].category), 1, prodfile);
        fwrite(&inv->products[i].purchasePrice, sizeof(float), 1, prodfile);
        fwrite(&inv->products[i].sellingPrice, sizeof(float), 1, prodfile);
        fwrite(&inv->products[i].minStockLevel, sizeof(int), 1, prodfile);
    }

    for(int i = 0; i < inv->batchCount; i++){
        fwrite(&inv->batches[i].batchId, sizeof(int), 1, batchfile);
        fwrite(&inv->batches[i].productId, sizeof(int), 1, batchfile);
        fwrite(&inv->batches[i].quantity, sizeof(int), 1, batchfile);
        fwrite(&inv->batches[i].day, sizeof(int), 1, batchfile);
        fwrite(&inv->batches[i].month, sizeof(int), 1, batchfile);
        fwrite(&inv->batches[i].year, sizeof(int), 1, batchfile);
    }

    fclose(prodfile);
    fclose(batchfile);

    if (!inv->salesHistoryReady) {
        printf(RED "[ERROR] Sale history was not loaded; movements.dat was not overwritten." RESET "\n");
        return;
    }
    if (inv->salesHistoryCount < 0 || inv->salesHistoryCount > MAX_SALES_HISTORY) {
        printf(RED "[ERROR] Invalid in-memory sale history; movements.dat was not saved." RESET "\n");
        return;
    }

    const char *temporaryPath = "movements.dat.tmp";
    FILE *historyfile = fopen(temporaryPath, "wb");
    if (historyfile == NULL) {
        printf(RED "[ERROR] Unable to write movements.dat." RESET "\n");
        return;
    }

    bool historyWriteSucceeded =
        fwrite(&inv->salesHistoryCount, sizeof(inv->salesHistoryCount), 1, historyfile) == 1;
    for (int i = 0; historyWriteSucceeded && i < inv->salesHistoryCount; i++) {
        const SaleRecord *sale = &inv->salesHistory[i];
        historyWriteSucceeded =
            fwrite(&sale->year, sizeof(sale->year), 1, historyfile) == 1 &&
            fwrite(&sale->month, sizeof(sale->month), 1, historyfile) == 1 &&
            fwrite(&sale->day, sizeof(sale->day), 1, historyfile) == 1 &&
            fwrite(&sale->hour, sizeof(sale->hour), 1, historyfile) == 1 &&
            fwrite(&sale->minute, sizeof(sale->minute), 1, historyfile) == 1 &&
            fwrite(&sale->productId, sizeof(sale->productId), 1, historyfile) == 1 &&
            fwrite(sale->productName, sizeof(sale->productName), 1, historyfile) == 1 &&
            fwrite(&sale->quantity, sizeof(sale->quantity), 1, historyfile) == 1 &&
            fwrite(&sale->total, sizeof(sale->total), 1, historyfile) == 1;
    }

    if (fclose(historyfile) != 0) {
        historyWriteSucceeded = false;
    }
    if (!historyWriteSucceeded || rename(temporaryPath, "movements.dat") != 0) {
        remove(temporaryPath);
        printf(RED "[ERROR] Unable to save movements.dat." RESET "\n");
    }
}

