/* Pantry Manager - PPS Hackathon
   Functions: 1) add pantry  2) add item  3) expiry-wise list  4) total & per-month value
   Level up : warn when an item is expired or about to expire                        */
#include <stdio.h>
#include <string.h>
#include <time.h>

#define MAX_PANTRIES 5
#define MAX_ITEMS    30
#define WARN_DAYS    7     /* warn if item expires within this many days */

struct Item {
    char  name[40];
    int   quantity;           /* number of units               */
    int   day, month, year;   /* expiry date                   */
    float price;              /* price per unit in rupees      */
};

struct Pantry {
    char        name[40];
    int         itemCount;
    struct Item items[MAX_ITEMS];
};

struct Pantry pantries[MAX_PANTRIES];
int pantryCount = 0;

/* ---------- small helpers ---------- */
void readLine(char *text, int size) {
    fgets(text, size, stdin);
    text[strcspn(text, "\n")] = '\0';
}

int readInt(const char *msg, int low, int high) {
    int value;
    while (1) {
        printf("%s", msg);
        if (scanf("%d", &value) == 1 && value >= low && value <= high) {
            getchar();               /* remove leftover newline */
            return value;
        }
        printf("  Invalid! Enter a number from %d to %d.\n", low, high);
        while (getchar() != '\n');   /* clear bad input */
    }
}

float readPrice(const char *msg) {
    float value;
    while (1) {
        printf("%s", msg);
        if (scanf("%f", &value) == 1 && value >= 0) {
            getchar();
            return value;
        }
        printf("  Invalid! Price cannot be negative.\n");
        while (getchar() != '\n');
    }
}

int   dateKey(struct Item it)  { return it.year * 10000 + it.month * 100 + it.day; }
float itemValue(struct Item it) { return it.quantity * it.price; }

/* days left until expiry (negative = already expired) */
int daysLeft(struct Item it) {
    time_t now = time(NULL);
    struct tm today = *localtime(&now);
    struct tm exp = {0};

    today.tm_hour = 12; today.tm_min = 0; today.tm_sec = 0; today.tm_isdst = -1;
    exp.tm_mday = it.day;
    exp.tm_mon  = it.month - 1;
    exp.tm_year = it.year - 1900;
    exp.tm_hour = 12;
    exp.tm_isdst = -1;

    double diff = difftime(mktime(&exp), mktime(&today)) / 86400.0;
    return (int)(diff + (diff >= 0 ? 0.5 : -0.5));   /* round to nearest day */
}

int choosePantry(void) {
    int i;
    if (pantryCount == 0) {
        printf("  No pantry yet. Add a pantry first.\n");
        return -1;
    }
    printf("\n  Your pantries:\n");
    for (i = 0; i < pantryCount; i++)
        printf("   %d. %s\n", i + 1, pantries[i].name);
    return readInt("  Choose pantry number: ", 1, pantryCount) - 1;
}

/* ---------- 1) add a pantry ---------- */
void addPantry(void) {
    if (pantryCount == MAX_PANTRIES) {
        printf("  Pantry limit reached!\n");
        return;
    }
    printf("  Enter pantry name (e.g. Kitchen, Fridge): ");
    readLine(pantries[pantryCount].name, 40);
    pantries[pantryCount].itemCount = 0;
    pantryCount++;
    printf("  Pantry added successfully.\n");
}

/* ---------- level up: expiry warning ---------- */
void printExpiryStatus(struct Item it) {
    int d = daysLeft(it);
    if (d < 0)
        printf("  WARNING: '%s' EXPIRED %d day(s) ago (%02d-%02d-%04d)!\n",
               it.name, -d, it.day, it.month, it.year);
    else if (d <= WARN_DAYS)
        printf("  WARNING: '%s' expires in %d day(s) (%02d-%02d-%04d)!\n",
               it.name, d, it.day, it.month, it.year);
}

/* ---------- 2) add item ---------- */
void addItem(void) {
    int p = choosePantry();
    if (p < 0) return;
    struct Pantry *pantry = &pantries[p];
    if (pantry->itemCount == MAX_ITEMS) {
        printf("  Item limit reached!\n");
        return;
    }
    struct Item *it = &pantry->items[pantry->itemCount];

    printf("  Item name: ");
    readLine(it->name, 40);
    it->quantity = readInt("  Quantity (units): ", 1, 10000);
    it->day      = readInt("  Expiry day (1-31): ", 1, 31);
    it->month    = readInt("  Expiry month (1-12): ", 1, 12);
    it->year     = readInt("  Expiry year (e.g. 2026): ", 2000, 2100);
    it->price    = readPrice("  Price per unit (Rs): ");

    pantry->itemCount++;
    printf("  Item added.\n");
    printExpiryStatus(*it);
}

/* sort items by expiry date (bubble sort on a copy) */
void sortItems(struct Item list[], int n) {
    int i, j;
    struct Item temp;
    for (i = 0; i < n - 1; i++)
        for (j = 0; j < n - 1 - i; j++)
            if (dateKey(list[j]) > dateKey(list[j + 1])) {
                temp = list[j];
                list[j] = list[j + 1];
                list[j + 1] = temp;
            }
}

/* ---------- 3) expiry-wise list ---------- */
void showList(void) {
    int p = choosePantry(), i, lastDate = -1;
    if (p < 0) return;
    struct Pantry *pantry = &pantries[p];
    if (pantry->itemCount == 0) {
        printf("  No items added yet.\n");
        return;
    }
    struct Item sorted[MAX_ITEMS];
    for (i = 0; i < pantry->itemCount; i++) sorted[i] = pantry->items[i];
    sortItems(sorted, pantry->itemCount);

    printf("\n  ===== Expiry-wise list: %s =====\n", pantry->name);
    for (i = 0; i < pantry->itemCount; i++) {
        if (dateKey(sorted[i]) != lastDate) {
            printf("\n  Expires %02d-%02d-%04d\n", sorted[i].day, sorted[i].month, sorted[i].year);
            lastDate = dateKey(sorted[i]);
        }
        int d = daysLeft(sorted[i]);
        printf("    %-20s Qty %-4d Rs %8.2f  [%s]\n",
               sorted[i].name, sorted[i].quantity, itemValue(sorted[i]),
               d < 0 ? "EXPIRED" : (d <= WARN_DAYS ? "EXPIRING SOON" : "OK"));
    }
}

/* ---------- 4) total value and value per expiry month ---------- */
void showValue(void) {
    int p = choosePantry(), i;
    if (p < 0) return;
    struct Pantry *pantry = &pantries[p];
    if (pantry->itemCount == 0) {
        printf("  No items added yet.\n");
        return;
    }
    struct Item sorted[MAX_ITEMS];
    for (i = 0; i < pantry->itemCount; i++) sorted[i] = pantry->items[i];
    sortItems(sorted, pantry->itemCount);

    float total = 0, monthValue = 0;
    printf("\n  ===== Value report: %s =====\n", pantry->name);
    for (i = 0; i < pantry->itemCount; i++) {
        monthValue += itemValue(sorted[i]);
        total      += itemValue(sorted[i]);
        /* print when the expiry month is about to change or the list ends */
        if (i == pantry->itemCount - 1 ||
            sorted[i + 1].month != sorted[i].month ||
            sorted[i + 1].year  != sorted[i].year) {
            printf("    Expiring %02d-%04d : Rs %.2f\n",
                   sorted[i].month, sorted[i].year, monthValue);
            monthValue = 0;
        }
    }
    printf("  ---------------------------\n");
    printf("  TOTAL PANTRY VALUE : Rs %.2f\n", total);
}

/* ---------- main menu ---------- */
int main(void) {
    int choice;
    do {
        printf("\n===== PANTRY MANAGER =====\n");
        printf(" 1. Add a pantry\n 2. Add an item\n 3. Show expiry-wise list\n");
        printf(" 4. Show total value and value per expiry month\n 5. Exit\n");
        choice = readInt("Enter choice: ", 1, 5);
        switch (choice) {
            case 1: addPantry(); break;
            case 2: addItem();   break;
            case 3: showList();  break;
            case 4: showValue(); break;
            case 5: printf("Thank you! Stay stocked.\n"); break;
        }
    } while (choice != 5);
    return 0;
}
