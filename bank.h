#ifndef BANK_H
#define BANK_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <limits.h>
#include <stdint.h>

#define MAX_ACCOUNTS 100
#define MAX_TRANSACTIONS 100
#define MAX_LOGIN_ATTEMPTS 3
#define DATA_FILE "accounts.dat"
#define ADMIN_FILE "admin.dat"

typedef struct {
    char type[30];
    long long amount;
    char details[70];
    char dateTime[30];
} Transaction;

typedef struct {
    int id;
    char name[60];
    char phone[20];
    uint64_t pinHash;
    uint64_t pinSalt;
    uint64_t panicPinHash;
    uint64_t panicPinSalt;
    int hasPanicPin;
    int panicAlert;
    char panicAlertTime[30];
    int failedAttempts;
    long long balance;
    long long dueBalance;
    int autoSavingsEnabled;
    int savingsPercent;
    long long savingsVault;
    long long savingsGoal;
    int active;
    int transactionCount;
    Transaction transactions[MAX_TRANSACTIONS];
} Account;

typedef struct {
    char username[30];
    uint64_t passSalt;
    uint64_t passHash;
} AdminCredentials;

extern Account accounts[MAX_ACCOUNTS];
extern int accountCount;
extern AdminCredentials adminCreds;

/* Part 1: Core, Security & File Handling */
void clearScreen(void);
void secureZero(void *ptr, size_t len);
uint64_t generateSalt(void);
uint64_t hashSecret(const char *secret, uint64_t salt);
void readMaskedInput(const char *prompt, char *output, int size);
void readText(const char *prompt, char *output, int size);
long long readNumber(const char *prompt);
void pauseScreen(void);
int isValidPIN(const char *pin);
void getCurrentDateTime(char *buffer, size_t size);
void saveData(void);
void loadData(void);
void saveAdminData(void);
void loadAdminData(void);
int findAccount(int id);
void addTransaction(Account *account, const char *type, long long amount, const char *details);
long long applyAutoDueSettlement(Account *account, long long incomingAmount);
long long applyAutoSavings(Account *account, long long netAmount);
void showReceipt(Account *account);
void showBalance(Account *account);
void showAccountInfo(Account *account);

/* Part 2: Customer Features */
void manageAutoSavings(Account *account);
void depositMoney(Account *account);
void withdrawMoney(Account *account);
void sendMoney(Account *sender, int panicMode);
void mobileRecharge(Account *account);
void payBill(Account *account);
void transactionHistory(Account *account);
void miniStatement(Account *account);
void changePIN(Account *account);
void resetPIN(void);
void createAccount(void);
void customerDashboard(int index, int panicMode);
void loginAccount(void);

/* Part 3: Admin Panel */
void searchAccount(void);
void viewAllAccounts(void);
void viewSecurityAlerts(void);
void changeAccountStatus(void);
void adminChangeUserPIN(void);
void adminDeleteAccount(void);
void adminResetAllAccounts(void);
void adminChangeCredentials(void);
void adminDashboard(void);

#endif
