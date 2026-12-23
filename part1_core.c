#include "bank.h"

#ifdef _WIN32
    #include <conio.h>
#else
    #include <termios.h>
    #include <unistd.h>
#endif

Account accounts[MAX_ACCOUNTS];
int accountCount = 0;
AdminCredentials adminCreds;

void clearScreen(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void secureZero(void *ptr, size_t len) {
    volatile unsigned char *p = (volatile unsigned char *)ptr;
    while (len--) {
        *p++ = 0;
    }
}

uint64_t generateSalt(void) {
    uint64_t s = (uint64_t)time(NULL);
    s ^= ((uint64_t)rand() << 32) ^ ((uint64_t)rand() << 16) ^ (uint64_t)rand();
    s ^= (s >> 33);
    s *= 0xff51afd7ed558ccdULL;
    s ^= (s >> 33);
    return s;
}

uint64_t hashSecret(const char *secret, uint64_t salt) {
    uint64_t hash = 14695981039346656037ULL ^ salt;

    for (int round = 0; round < 1000; round++) {
        for (size_t i = 0; secret[i] != '\0'; i++) {
            hash ^= (unsigned char)secret[i];
            hash *= 1099511628211ULL;
        }
        hash ^= salt + (uint64_t)round;
        hash ^= (hash >> 30);
        hash *= 0xbf58476d1ce4e5b9ULL;
        hash ^= (hash >> 27);
        hash *= 0x94d049bb133111ebULL;
        hash ^= (hash >> 31);
    }

    return hash;
}

int getHiddenChar(void) {
#ifdef _WIN32
    return _getch();
#else
    struct termios oldt, newt;
    int ch;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return ch;
#endif
}

void readMaskedInput(const char *prompt, char *output, int size) {
    printf("%s", prompt);
    fflush(stdout);

    int i = 0;
    int ch;

    while (1) {
        ch = getHiddenChar();

        if (ch == '\r' || ch == '\n') {
            break;
        } else if (ch == '\b' || ch == 127) {
            if (i > 0) {
                i--;
                printf("\b \b");
                fflush(stdout);
            }
        } else if (isprint(ch) && i < size - 1) {
            output[i++] = (char)ch;
            printf("*");
            fflush(stdout);
        }
    }

    output[i] = '\0';
    printf("\n");
}

void readText(const char *prompt, char *output, int size) {
    printf("%s", prompt);

    if (fgets(output, size, stdin) == NULL) {
        printf("\nInput error. Exiting...\n");
        exit(1);
    }

    size_t len = strlen(output);

    if (len > 0 && output[len - 1] == '\n') {
        output[len - 1] = '\0';
    } else {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF);
    }
}

long long readNumber(const char *prompt) {
    char input[100];
    char *end;
    long long value;

    while (1) {
        readText(prompt, input, sizeof(input));

        value = strtoll(input, &end, 10);

        while (isspace((unsigned char)*end)) {
            end++;
        }

        if (input[0] != '\0' && *end == '\0') {
            return value;
        }

        printf("Invalid input! Please enter a number.\n");
    }
}

void pauseScreen(void) {
    char temp[10];
    readText("\nPress Enter to continue...", temp, sizeof(temp));
}

int isValidPIN(const char *pin) {
    return (strlen(pin) == 4 && strspn(pin, "0123456789") == 4);
}

void getCurrentDateTime(char *buffer, size_t size) {
    time_t now = time(NULL);
    struct tm *currentTime = localtime(&now);

    if (currentTime != NULL) {
        strftime(buffer, size, "%d-%m-%Y %H:%M:%S", currentTime);
    } else {
        snprintf(buffer, size, "Unknown");
    }
}

void saveData(void) {
    FILE *file = fopen(DATA_FILE, "wb");

    if (file == NULL) {
        printf("Error: Could not save account data!\n");
        return;
    }

    fwrite(&accountCount, sizeof(int), 1, file);
    fwrite(accounts, sizeof(Account), accountCount, file);

    fclose(file);
}

void loadData(void) {
    FILE *file = fopen(DATA_FILE, "rb");

    if (file == NULL) {
        accountCount = 0;
        return;
    }

    if (fread(&accountCount, sizeof(int), 1, file) != 1 ||
        accountCount < 0 || accountCount > MAX_ACCOUNTS) {
        accountCount = 0;
        fclose(file);
        return;
    }

    if (fread(accounts, sizeof(Account), accountCount, file)
        != (size_t)accountCount) {
        accountCount = 0;
    }

    fclose(file);
}

void saveAdminData(void) {
    FILE *file = fopen(ADMIN_FILE, "wb");
    if (file == NULL) {
        printf("Error: Could not save admin credentials!\n");
        return;
    }
    fwrite(&adminCreds, sizeof(AdminCredentials), 1, file);
    fclose(file);
}

void loadAdminData(void) {
    FILE *file = fopen(ADMIN_FILE, "rb");
    if (file != NULL) {
        if (fread(&adminCreds, sizeof(AdminCredentials), 1, file) == 1 &&
            adminCreds.username[0] != '\0') {
            fclose(file);
            return;
        }
        fclose(file);
    }

    memset(&adminCreds, 0, sizeof(AdminCredentials));
    snprintf(adminCreds.username, sizeof(adminCreds.username), "admin");
    adminCreds.passSalt = 0xA1B2C3D4E5F60718ULL;
    adminCreds.passHash = hashSecret("admin123", adminCreds.passSalt);
    saveAdminData();
}

int findAccount(int id) {
    for (int i = 0; i < accountCount; i++) {
        if (accounts[i].id == id) {
            return i;
        }
    }
    return -1;
}

void addTransaction(Account *account, const char *type,
                    long long amount, const char *details) {
    if (account->transactionCount >= MAX_TRANSACTIONS) {
        for (int i = 1; i < MAX_TRANSACTIONS; i++) {
            account->transactions[i - 1] = account->transactions[i];
        }
        account->transactionCount = MAX_TRANSACTIONS - 1;
    }

    Transaction *t = &account->transactions[account->transactionCount];

    snprintf(t->type, sizeof(t->type), "%s", type);
    snprintf(t->details, sizeof(t->details), "%s", details);
    t->amount = amount;
    getCurrentDateTime(t->dateTime, sizeof(t->dateTime));

    account->transactionCount++;
}

long long applyAutoDueSettlement(Account *account, long long incomingAmount) {
    if (account->dueBalance <= 0 || incomingAmount <= 0) {
        return incomingAmount;
    }

    long long settled = 0;

    if (incomingAmount >= account->dueBalance) {
        settled = account->dueBalance;
        incomingAmount -= settled;
        account->dueBalance = 0;
    } else {
        settled = incomingAmount;
        account->dueBalance -= settled;
        incomingAmount = 0;
    }

    char note[60];
    snprintf(note, sizeof(note), "Auto settled (Due left: %lld Tk)", account->dueBalance);
    addTransaction(account, "Due Settlement", settled, note);

    return incomingAmount;
}

long long applyAutoSavings(Account *account, long long netAmount) {
    if (!account->autoSavingsEnabled || account->savingsPercent <= 0 || netAmount <= 0) {
        return netAmount;
    }

    long long saved = (netAmount * account->savingsPercent) / 100;
    if (saved <= 0) {
        return netAmount;
    }

    if (account->savingsVault <= LLONG_MAX - saved) {
        account->savingsVault += saved;
        netAmount -= saved;
        char note[60];
        snprintf(note, sizeof(note), "%d%% auto-saved to Vault", account->savingsPercent);
        addTransaction(account, "Auto-Savings", saved, note);
    }

    return netAmount;
}

void showReceipt(Account *account) {
    if (account->transactionCount == 0) {
        printf("No transaction available.\n");
        return;
    }

    Transaction *t = &account->transactions[account->transactionCount - 1];

    printf("\n========== TRANSACTION RECEIPT ==========\n");
    printf("Account ID  : %d\n", account->id);
    printf("Name        : %s\n", account->name);
    printf("Type        : %s\n", t->type);
    printf("Amount      : %lld Tk\n", t->amount);
    printf("Details     : %s\n", t->details);
    printf("Date        : %s\n", t->dateTime);
    printf("Balance     : %lld Tk\n", account->balance);
    printf("Due Balance : %lld Tk\n", account->dueBalance);
    printf("=========================================\n");
}

void showBalance(Account *account) {
    printf("\nCurrent Balance : %lld Tk\n", account->balance);
    printf("Pending Due     : %lld Tk\n", account->dueBalance);
    printf("Savings Vault   : %lld Tk (Auto-Savings: %s)\n",
           account->savingsVault,
           account->autoSavingsEnabled ? "ON" : "OFF");
}

void showAccountInfo(Account *account) {
    printf("\n========== ACCOUNT INFORMATION ==========\n");
    printf("Account ID   : %d\n", account->id);
    printf("Name         : %s\n", account->name);
    printf("Phone        : %s\n", account->phone);
    printf("Balance      : %lld Tk\n", account->balance);
    printf("Due Balance  : %lld Tk\n", account->dueBalance);
    printf("Savings Vault: %lld Tk\n", account->savingsVault);
    printf("Auto-Savings : %s (%d%%)\n",
           account->autoSavingsEnabled ? "ON" : "OFF",
           account->savingsPercent);
    printf("Status       : %s\n", account->active ? "Active" : "Blocked");
    printf("=========================================\n");
}
