#include "bank.h"

void searchAccount(void) {
    int id = (int)readNumber("Enter Account ID: ");
    int index = findAccount(id);

    if (index == -1) {
        printf("Account not found!\n");
        return;
    }

    showAccountInfo(&accounts[index]);
}

void viewAllAccounts(void) {
    printf("\n========== ALL BANK ACCOUNTS ==========\n");

    if (accountCount == 0) {
        printf("No accounts available.\n");
        return;
    }

    for (int i = 0; i < accountCount; i++) {
        printf("\nID: %d | Name: %s | Bal: %lld Tk | Vault: %lld Tk | Due: %lld Tk | %s",
               accounts[i].id,
               accounts[i].name,
               accounts[i].balance,
               accounts[i].savingsVault,
               accounts[i].dueBalance,
               accounts[i].active ? "Active" : "Blocked");
        if (accounts[i].panicAlert) {
            printf(" [!! PANIC ALERT !!]");
        }
        printf("\n");
    }

    printf("=======================================\n");
}

void viewSecurityAlerts(void) {
    printf("\n========== SILENT SECURITY ALERTS ==========\n");
    int found = 0;

    for (int i = 0; i < accountCount; i++) {
        if (accounts[i].panicAlert) {
            found = 1;
            printf("ALERT -> ID: %d | Name: %s | Phone: %s | Status: %s | Time: %s\n",
                   accounts[i].id,
                   accounts[i].name,
                   accounts[i].phone,
                   accounts[i].active ? "Active" : "Blocked",
                   accounts[i].panicAlertTime);
        }
    }

    if (!found) {
        printf("No active security alerts.\n");
        return;
    }

    printf("============================================\n");
    char ans[10];
    readText("\nClear all alerts? (Y/N): ", ans, sizeof(ans));
    if (toupper((unsigned char)ans[0]) == 'Y') {
        for (int i = 0; i < accountCount; i++) {
            accounts[i].panicAlert = 0;
            accounts[i].panicAlertTime[0] = '\0';
        }
        saveData();
        printf("All alerts cleared.\n");
    }
}

void changeAccountStatus(void) {
    int id = (int)readNumber("Enter Account ID: ");
    int index = findAccount(id);

    if (index == -1) {
        printf("Account not found!\n");
        return;
    }

    accounts[index].active = !accounts[index].active;
    if (accounts[index].active) {
        accounts[index].failedAttempts = 0;
    }

    saveData();
    printf("Account status changed to: %s\n",
           accounts[index].active ? "Active (Unblocked)" : "Blocked");
}

void adminChangeUserPIN(void) {
    printf("========== ADMIN: CHANGE USER PIN ==========\n");
    int id = (int)readNumber("Enter Account ID: ");
    int index = findAccount(id);

    if (index == -1) {
        printf("Account not found!\n");
        return;
    }

    printf("Target Account: %s (ID: %d)\n", accounts[index].name, accounts[index].id);
    printf("1. Change Primary PIN\n");
    printf("2. Change / Set Panic PIN\n");

    int mode = (int)readNumber("Select PIN Type: ");
    if (mode != 1 && mode != 2) {
        printf("Invalid choice!\n");
        return;
    }

    char newPIN[10], confirmPIN[10];
    readMaskedInput("Enter New 4-digit PIN: ", newPIN, sizeof(newPIN));

    if (!isValidPIN(newPIN)) {
        secureZero(newPIN, sizeof(newPIN));
        printf("PIN must contain exactly 4 digits!\n");
        return;
    }

    if (mode == 1 && accounts[index].hasPanicPin &&
        hashSecret(newPIN, accounts[index].panicPinSalt) == accounts[index].panicPinHash) {
        secureZero(newPIN, sizeof(newPIN));
        printf("Primary PIN cannot match Panic PIN!\n");
        return;
    }

    if (mode == 2 &&
        hashSecret(newPIN, accounts[index].pinSalt) == accounts[index].pinHash) {
        secureZero(newPIN, sizeof(newPIN));
        printf("Panic PIN must be different from Primary PIN!\n");
        return;
    }

    readMaskedInput("Confirm New 4-digit PIN: ", confirmPIN, sizeof(confirmPIN));
    if (strcmp(newPIN, confirmPIN) != 0) {
        secureZero(newPIN, sizeof(newPIN));
        secureZero(confirmPIN, sizeof(confirmPIN));
        printf("PINs do not match!\n");
        return;
    }

    if (mode == 1) {
        accounts[index].pinSalt = generateSalt();
        accounts[index].pinHash = hashSecret(newPIN, accounts[index].pinSalt);
        accounts[index].failedAttempts = 0;
        printf("Primary PIN updated successfully for %s!\n", accounts[index].name);
    } else {
        accounts[index].panicPinSalt = generateSalt();
        accounts[index].panicPinHash = hashSecret(newPIN, accounts[index].panicPinSalt);
        accounts[index].hasPanicPin = 1;
        printf("Panic PIN updated successfully for %s!\n", accounts[index].name);
    }

    secureZero(newPIN, sizeof(newPIN));
    secureZero(confirmPIN, sizeof(confirmPIN));
    saveData();
}

void adminDeleteAccount(void) {
    printf("========== ADMIN: DELETE ACCOUNT ==========\n");
    int id = (int)readNumber("Enter Account ID to Delete: ");
    int index = findAccount(id);

    if (index == -1) {
        printf("Account not found!\n");
        return;
    }

    printf("\nAccount Details:\n");
    printf("ID      : %d\n", accounts[index].id);
    printf("Name    : %s\n", accounts[index].name);
    printf("Phone   : %s\n", accounts[index].phone);
    printf("Balance : %lld Tk | Vault: %lld Tk | Due: %lld Tk\n",
           accounts[index].balance, accounts[index].savingsVault, accounts[index].dueBalance);

    char confirm[10];
    readText("\nAre you sure you want to permanently delete this account? (Y/N): ",
             confirm, sizeof(confirm));

    if (toupper((unsigned char)confirm[0]) != 'Y') {
        printf("Account deletion cancelled.\n");
        return;
    }

    for (int i = index; i < accountCount - 1; i++) {
        accounts[i] = accounts[i + 1];
    }
    secureZero(&accounts[accountCount - 1], sizeof(Account));
    accountCount--;
    saveData();

    printf("Account ID %d deleted permanently!\n", id);
}

void adminResetAllAccounts(void) {
    printf("========== ADMIN: RESET ALL DATA ==========\n");
    if (accountCount == 0) {
        printf("No accounts exist to delete.\n");
        return;
    }

    char confirm[10];
    readText("WARNING: Delete ALL accounts and clear database permanently? (Y/N): ",
             confirm, sizeof(confirm));

    if (toupper((unsigned char)confirm[0]) == 'Y') {
        secureZero(accounts, sizeof(accounts));
        accountCount = 0;
        remove(DATA_FILE);
        printf("All accounts and saved data have been permanently removed!\n");
    } else {
        printf("Operation cancelled.\n");
    }
}

void adminChangeCredentials(void) {
    printf("====== ADMIN: CHANGE USERNAME & PASSWORD ======\n");
    printf("Current Admin Username: %s\n\n", adminCreds.username);

    char currentPass[30];
    readMaskedInput("Enter Current Admin Password: ", currentPass, sizeof(currentPass));
    uint64_t checkHash = hashSecret(currentPass, adminCreds.passSalt);
    secureZero(currentPass, sizeof(currentPass));

    if (checkHash != adminCreds.passHash) {
        printf("Incorrect current admin password!\n");
        return;
    }

    char newUsername[30];
    readText("Enter New Admin Username (leave blank to keep current): ",
             newUsername, sizeof(newUsername));

    char newPass[30], confirmPass[30];
    readMaskedInput("Enter New Admin Password (leave blank to keep current): ",
                    newPass, sizeof(newPass));

    if (newPass[0] != '\0') {
        if (strlen(newPass) < 4) {
            secureZero(newPass, sizeof(newPass));
            printf("Password must be at least 4 characters long!\n");
            return;
        }
        readMaskedInput("Confirm New Admin Password: ", confirmPass, sizeof(confirmPass));
        if (strcmp(newPass, confirmPass) != 0) {
            secureZero(newPass, sizeof(newPass));
            secureZero(confirmPass, sizeof(confirmPass));
            printf("Passwords do not match!\n");
            return;
        }
        adminCreds.passSalt = generateSalt();
        adminCreds.passHash = hashSecret(newPass, adminCreds.passSalt);
        secureZero(newPass, sizeof(newPass));
        secureZero(confirmPass, sizeof(confirmPass));
    }

    if (newUsername[0] != '\0') {
        snprintf(adminCreds.username, sizeof(adminCreds.username), "%s", newUsername);
    }

    saveAdminData();
    printf("\nAdmin credentials updated and saved permanently!\n");
    printf("Active Admin Username: %s\n", adminCreds.username);
}

void adminDashboard(void) {
    clearScreen();
    printf("========== ADMIN LOGIN ==========\n");

    char username[30], password[30];

    readText("Admin Username: ", username, sizeof(username));
    readMaskedInput("Admin Password: ", password, sizeof(password));

    uint64_t enteredHash = hashSecret(password, adminCreds.passSalt);
    secureZero(password, sizeof(password));

    if (strcmp(username, adminCreds.username) != 0 || enteredHash != adminCreds.passHash) {
        printf("Invalid admin credentials!\n");
        return;
    }

    int choice;
    do {
        clearScreen();
        printf("========== ADMIN DASHBOARD ==========\n");
        printf("Logged in as: %s\n", adminCreds.username);
        printf("-------------------------------------\n");
        printf("1. View All Accounts\n");
        printf("2. Search Account\n");
        printf("3. Activate / Deactivate (Unblock) Account\n");
        printf("4. Total Account Count\n");
        printf("5. View Security Alerts (Panic Log)\n");
        printf("6. Change User PIN (Primary / Panic)\n");
        printf("7. Delete Single Account\n");
        printf("8. Reset / Delete All Accounts\n");
        printf("9. Change Admin Username & Password\n");
        printf("10. Logout\n");

        choice = (int)readNumber("\nEnter Choice: ");
        clearScreen();

        switch (choice) {
            case 1: viewAllAccounts(); break;
            case 2: searchAccount(); break;
            case 3: changeAccountStatus(); break;
            case 4: printf("Total Accounts: %d\n", accountCount); break;
            case 5: viewSecurityAlerts(); break;
            case 6: adminChangeUserPIN(); break;
            case 7: adminDeleteAccount(); break;
            case 8: adminResetAllAccounts(); break;
            case 9: adminChangeCredentials(); break;
            case 10: printf("Admin logged out.\n"); break;
            default: printf("Invalid choice!\n");
        }

        if (choice != 10) {
            pauseScreen();
        }

    } while (choice != 10);
}

int main(void) {
    srand((unsigned int)time(NULL));
    loadData();
    loadAdminData();

    int choice;

    do {
        clearScreen();
        printf("============================================\n");
        printf("          DIGITAL BANKING SYSTEM            \n");
        printf("============================================\n");
        printf("\n1. Create New Account\n");
        printf("2. Login to Account\n");
        printf("3. Reset PIN\n");
        printf("4. Admin Dashboard\n");
        printf("5. Exit\n");

        choice = (int)readNumber("\nEnter Your Choice: ");

        switch (choice) {
            case 1:
                createAccount();
                pauseScreen();
                break;
            case 2:
                loginAccount();
                pauseScreen();
                break;
            case 3:
                resetPIN();
                pauseScreen();
                break;
            case 4:
                adminDashboard();
                pauseScreen();
                break;
            case 5:
                saveData();
                saveAdminData();
                clearScreen();
                printf("Thank you for using Digital Banking System!\n");
                break;
            default:
                printf("Invalid choice! Try again.\n");        }

    } while (choice != 5);

    return 0;
}
