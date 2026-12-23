#include "bank.h"

void manageAutoSavings(Account *account) {
    int choice;
    do {
        clearScreen();
        printf("========== AUTO-SAVINGS VAULT ==========\n");
        printf("Auto-Savings Mode : %s\n", account->autoSavingsEnabled ? "ON" : "OFF");
        printf("Save Percentage   : %d%%\n", account->savingsPercent);
        printf("Vault Balance     : %lld Tk\n", account->savingsVault);
        printf("Savings Goal      : %lld Tk\n", account->savingsGoal);
        printf("----------------------------------------\n");
        printf("1. Turn Auto-Savings %s\n", account->autoSavingsEnabled ? "OFF" : "ON");
        printf("2. Set Savings Percentage (1%% - 50%%)\n");
        printf("3. Set Savings Goal\n");
        printf("4. Withdraw from Vault to Main Balance\n");
        printf("5. Back to Dashboard\n");

        choice = (int)readNumber("\nEnter Choice: ");
        clearScreen();

        switch (choice) {
            case 1:
                account->autoSavingsEnabled = !account->autoSavingsEnabled;
                if (account->autoSavingsEnabled && account->savingsPercent == 0) {
                    account->savingsPercent = 10;
                }
                saveData();
                printf("Auto-Savings Mode is now %s!\n",
                       account->autoSavingsEnabled ? "ON" : "OFF");
                break;

            case 2: {
                long long pct = readNumber("Enter Savings Percentage (1 - 50): ");
                if (pct < 1 || pct > 50) {
                    printf("Invalid percentage! Must be between 1 and 50.\n");
                } else {
                    account->savingsPercent = (int)pct;
                    saveData();
                    printf("Auto-Savings percentage updated to %lld%%!\n", pct);
                }
                break;
            }

            case 3: {
                long long goal = readNumber("Enter New Savings Goal (Tk): ");
                if (goal < 0) {
                    printf("Invalid goal amount!\n");
                } else {
                    account->savingsGoal = goal;
                    saveData();
                    printf("Savings goal set to %lld Tk!\n", goal);
                }
                break;
            }

            case 4: {
                if (account->savingsVault <= 0) {
                    printf("Your Savings Vault is empty!\n");
                    break;
                }
                if (account->savingsGoal > 0 && account->savingsVault < account->savingsGoal) {
                    printf("Goal not reached yet! (%lld / %lld Tk)\n",
                           account->savingsVault, account->savingsGoal);
                    char confirm[10];
                    readText("Break vault early? (Y/N): ", confirm, sizeof(confirm));
                    if (toupper((unsigned char)confirm[0]) != 'Y') {
                        printf("Cancelled.\n");
                        break;
                    }
                }
                long long amount = readNumber("Enter Amount to Transfer to Main Balance: ");
                if (amount <= 0 || amount > account->savingsVault) {
                    printf("Invalid amount!\n");
                } else {
                    account->savingsVault -= amount;
                    account->balance += amount;
                    addTransaction(account, "Vault Withdraw", amount, "Moved to Main Balance");
                    saveData();
                    printf("%lld Tk moved to Main Balance!\n", amount);
                }
                break;
            }

            case 5:
                break;

            default:
                printf("Invalid choice!\n");
        }

        if (choice != 5) {
            pauseScreen();
        }

    } while (choice != 5);
}

void depositMoney(Account *account) {
    char agentId[30];
    readText("Enter Agent ID: ", agentId, sizeof(agentId));
    if (agentId[0] == '\0') {
        printf("Agent ID cannot be empty!\n");
        return;
    }

    long long amount = readNumber("Enter Deposit Amount: ");

    if (amount <= 0 || account->balance > LLONG_MAX - amount) {
        printf("Invalid amount or balance limit exceeded!\n");
        return;
    }

    long long previousDue = account->dueBalance;

    char details[70];
    snprintf(details, sizeof(details), "From Agent ID: %s", agentId);
    addTransaction(account, "Deposit", amount, details);

    long long afterDue = applyAutoDueSettlement(account, amount);
    long long beforeSavings = afterDue;
    long long netToBalance = applyAutoSavings(account, afterDue);

    account->balance += netToBalance;
    saveData();

    printf("\nDeposit successful from Agent ID: %s!\n", agentId);
    if (previousDue > 0) {
        printf("Auto Due Settled : %lld Tk\n", amount - afterDue);
    }
    if (beforeSavings > netToBalance) {
        printf("Auto-Saved Vault : %lld Tk\n", beforeSavings - netToBalance);
    }
    printf("Added to Balance : %lld Tk\n", netToBalance);
    showReceipt(account);
}

void withdrawMoney(Account *account) {
    char agentId[30];
    readText("Enter Agent ID: ", agentId, sizeof(agentId));
    if (agentId[0] == '\0') {
        printf("Agent ID cannot be empty!\n");
        return;
    }

    long long amount = readNumber("Enter Withdraw Amount: ");

    if (amount <= 0) {
        printf("Invalid amount!\n");
        return;
    }

    if (amount > account->balance) {
        printf("Insufficient balance!\n");
        return;
    }

    account->balance -= amount;

    char details[70];
    snprintf(details, sizeof(details), "To Agent ID: %s", agentId);
    addTransaction(account, "Withdraw", amount, details);
    saveData();

    printf("\nWithdrawal successful to Agent ID: %s!\n", agentId);
    showReceipt(account);
}

void sendMoney(Account *sender, int panicMode) {
    if (panicMode) {
        sender->active = 0;
        saveData();
        printf("\nYour account is blocked\n");
        return;
    }

    int receiverID = (int)readNumber("Enter Receiver Account ID: ");
    int receiverIndex = findAccount(receiverID);

    if (receiverIndex == -1 || receiverID == sender->id) {
        printf("Invalid receiver account!\n");
        return;
    }

    Account *receiver = &accounts[receiverIndex];

    if (!receiver->active) {
        printf("Receiver account is blocked/deactivated!\n");
        return;
    }

    printf("Receiver Name: %s\n", receiver->name);

    long long amount = readNumber("Enter Amount: ");

    if (amount <= 0 || amount > sender->balance) {
        printf("Invalid amount or insufficient balance!\n");
        return;
    }

    if (receiver->balance > LLONG_MAX - amount) {
        printf("Receiver balance limit exceeded!\n");
        return;
    }

    char pin[10];
    readMaskedInput("Enter Your PIN to Confirm Transfer: ", pin, sizeof(pin));
    uint64_t enteredHash = hashSecret(pin, sender->pinSalt);
    secureZero(pin, sizeof(pin));

    if (enteredHash != sender->pinHash) {
        printf("Incorrect PIN! Transaction cancelled.\n");
        return;
    }

    sender->balance -= amount;

    char details[70];
    snprintf(details, sizeof(details), "Sent to Account %d", receiverID);
    addTransaction(sender, "Transfer Out", amount, details);

    snprintf(details, sizeof(details), "Received from Account %d", sender->id);
    addTransaction(receiver, "Transfer In", amount, details);

    long long afterDue = applyAutoDueSettlement(receiver, amount);
    long long netForReceiver = applyAutoSavings(receiver, afterDue);
    receiver->balance += netForReceiver;

    saveData();

    printf("\nMoney transferred successfully!\n");
    showReceipt(sender);
}

void mobileRecharge(Account *account) {
    char mobile[20];
    readText("Enter Mobile Number: ", mobile, sizeof(mobile));

    long long amount = readNumber("Enter Recharge Amount: ");

    if (amount <= 0 || amount > account->balance) {
        printf("Invalid amount or insufficient balance!\n");
        return;
    }

    account->balance -= amount;
    addTransaction(account, "Mobile Recharge", amount, mobile);
    saveData();

    printf("\nMobile recharge successful!\n");
    showReceipt(account);
}

void payBill(Account *account) {
    printf("\n1. Electricity Bill\n");
    printf("2. Gas Bill\n");
    printf("3. Internet Bill\n");
    printf("4. Water Bill\n");

    int choice = (int)readNumber("Select Bill Type: ");
    const char *billType;

    switch (choice) {
        case 1: billType = "Electricity Bill"; break;
        case 2: billType = "Gas Bill"; break;
        case 3: billType = "Internet Bill"; break;
        case 4: billType = "Water Bill"; break;
        default:
            printf("Invalid choice!\n");
            return;
    }

    char payId[25];
    readText("Enter Pay ID: ", payId, sizeof(payId));
    if (payId[0] == '\0') {
        snprintf(payId, sizeof(payId), "N/A");
    }

    long long amount = readNumber("Enter Bill Amount: ");

    if (amount <= 0) {
        printf("Invalid amount!\n");
        return;
    }

    if (amount > account->balance) {
        long long extraNeeded = amount - account->balance;

        if (account->dueBalance > LLONG_MAX - extraNeeded) {
            printf("Due balance limit exceeded!\n");
            return;
        }

        printf("\nInsufficient balance! (Available: %lld Tk, Needed: %lld Tk)\n",
               account->balance, amount);
        printf("Due %lld Tk — Agree? (Y/N): ", extraNeeded);

        char agree[10];
        readText("", agree, sizeof(agree));

        if (toupper((unsigned char)agree[0]) != 'Y') {
            printf("Bill payment cancelled.\n");
            return;
        }

        long long usedFromBalance = account->balance;
        account->balance = 0;
        account->dueBalance += extraNeeded;

        char details[70];
        snprintf(details, sizeof(details), "%s | PayID:%s (Paid:%lld, Due:%lld)",
                 billType, payId, usedFromBalance, extraNeeded);

        addTransaction(account, "Bill Payment", amount, details);
        saveData();

        printf("\nBill payment successful! (Pay ID: %s) %lld Tk added to Due (Total Due: %lld Tk).\n",
               payId, extraNeeded, account->dueBalance);
        showReceipt(account);
        return;
    }

    account->balance -= amount;

    char details[70];
    snprintf(details, sizeof(details), "%s | PayID:%s", billType, payId);
    addTransaction(account, "Bill Payment", amount, details);
    saveData();

    printf("\nBill payment successful! (Pay ID: %s)\n", payId);
    showReceipt(account);
}

void transactionHistory(Account *account) {
    printf("\n========== TRANSACTION HISTORY ==========\n");

    if (account->transactionCount == 0) {
        printf("No transaction found.\n");
        return;
    }

    for (int i = 0; i < account->transactionCount; i++) {
        Transaction *t = &account->transactions[i];
        printf("\nTransaction %d\n", i + 1);
        printf("Type    : %s\n", t->type);
        printf("Amount  : %lld Tk\n", t->amount);
        printf("Details : %s\n", t->details);
        printf("Date    : %s\n", t->dateTime);
    }

    printf("\n=========================================\n");
}

void miniStatement(Account *account) {
    int count = account->transactionCount;
    int start = count > 5 ? count - 5 : 0;

    printf("\n========== MINI STATEMENT ==========\n");

    if (count == 0) {
        printf("No transaction found.\n");
        return;
    }

    for (int i = start; i < count; i++) {
        Transaction *t = &account->transactions[i];
        printf("%s | %s | %lld Tk\n",
               t->dateTime, t->type, t->amount);
    }

    printf("====================================\n");
}

void changePIN(Account *account) {
    char oldPIN[10], newPIN[10], confirmPIN[10];

    readMaskedInput("Enter Current PIN: ", oldPIN, sizeof(oldPIN));
    uint64_t oldHash = hashSecret(oldPIN, account->pinSalt);
    secureZero(oldPIN, sizeof(oldPIN));

    if (oldHash != account->pinHash) {
        printf("Incorrect PIN!\n");
        return;
    }

    readMaskedInput("Enter New 4-digit PIN: ", newPIN, sizeof(newPIN));
    if (!isValidPIN(newPIN)) {
        secureZero(newPIN, sizeof(newPIN));
        printf("PIN must contain exactly 4 digits.\n");
        return;
    }

    if (account->hasPanicPin &&
        hashSecret(newPIN, account->panicPinSalt) == account->panicPinHash) {
        secureZero(newPIN, sizeof(newPIN));
        printf("Cannot use this PIN. Choose a different 4-digit PIN.\n");
        return;
    }

    readMaskedInput("Confirm New 4-digit PIN: ", confirmPIN, sizeof(confirmPIN));
    if (strcmp(newPIN, confirmPIN) != 0) {
        secureZero(newPIN, sizeof(newPIN));
        secureZero(confirmPIN, sizeof(confirmPIN));
        printf("PINs do not match!\n");
        return;
    }

    account->pinSalt = generateSalt();
    account->pinHash = hashSecret(newPIN, account->pinSalt);

    secureZero(newPIN, sizeof(newPIN));
    secureZero(confirmPIN, sizeof(confirmPIN));

    saveData();
    printf("PIN changed successfully!\n");
}

void resetPIN(void) {
    clearScreen();
    printf("========== RESET PIN ==========\n");
    printf("1. Reset Primary PIN\n");
    printf("2. Reset / Set Panic PIN\n");

    int mode = (int)readNumber("\nEnter Choice: ");
    if (mode != 1 && mode != 2) {
        printf("Invalid choice!\n");
        return;
    }

    int id = (int)readNumber("Enter Account ID: ");
    int index = findAccount(id);

    if (index == -1) {
        printf("Account not found!\n");
        return;
    }

    char phone[20], newPIN[10], confirmPIN[10];

    readText("Enter Registered Mobile Number: ", phone, sizeof(phone));
    if (strcmp(phone, accounts[index].phone) != 0) {
        printf("Mobile number verification failed!\n");
        return;
    }

    readMaskedInput("Enter New 4-digit PIN: ", newPIN, sizeof(newPIN));
    if (!isValidPIN(newPIN)) {
        secureZero(newPIN, sizeof(newPIN));
        printf("PIN must contain exactly 4 digits.\n");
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
        printf("Primary PIN reset successfully!\n");
    } else {
        accounts[index].panicPinSalt = generateSalt();
        accounts[index].panicPinHash = hashSecret(newPIN, accounts[index].panicPinSalt);
        accounts[index].hasPanicPin = 1;
        printf("Panic PIN updated successfully!\n");
    }

    secureZero(newPIN, sizeof(newPIN));
    secureZero(confirmPIN, sizeof(confirmPIN));
    saveData();
}

void createAccount(void) {
    clearScreen();
    printf("========== CREATE NEW ACCOUNT ==========\n");

    if (accountCount >= MAX_ACCOUNTS) {
        printf("Maximum account limit reached!\n");
        return;
    }

    Account newAccount = {0};

    int maxID = 1000;
    for (int i = 0; i < accountCount; i++) {
        if (accounts[i].id > maxID) {
            maxID = accounts[i].id;
        }
    }
    newAccount.id = maxID + 1;

    readText("Enter Full Name: ", newAccount.name, sizeof(newAccount.name));
    readText("Enter Mobile Number: ", newAccount.phone, sizeof(newAccount.phone));

    char pin[10], confirmPin[10];
    while (1) {
        readMaskedInput("Create 4-digit PIN: ", pin, sizeof(pin));
        if (!isValidPIN(pin)) {
            printf("PIN must contain exactly 4 digits.\n");
            continue;
        }
        readMaskedInput("Confirm 4-digit PIN: ", confirmPin, sizeof(confirmPin));
        if (strcmp(pin, confirmPin) != 0) {
            printf("PINs do not match! Try again.\n");
        } else {
            break;
        }
    }

    newAccount.pinSalt = generateSalt();
    newAccount.pinHash = hashSecret(pin, newAccount.pinSalt);

    char setBackup[10];
    readText("Set Secondary Safety PIN? (Y/N): ", setBackup, sizeof(setBackup));
    if (toupper((unsigned char)setBackup[0]) == 'Y') {
        char pPin[10], confirmPPin[10];
        while (1) {
            readMaskedInput("Create 4-digit Secondary PIN: ", pPin, sizeof(pPin));
            if (!isValidPIN(pPin)) {
                printf("PIN must contain exactly 4 digits.\n");
                continue;
            }
            if (strcmp(pPin, pin) == 0) {
                printf("Secondary PIN must be different from Primary PIN!\n");
                continue;
            }
            readMaskedInput("Confirm Secondary PIN: ", confirmPPin, sizeof(confirmPPin));
            if (strcmp(pPin, confirmPPin) != 0) {
                printf("PINs do not match! Try again.\n");
            } else {
                newAccount.panicPinSalt = generateSalt();
                newAccount.panicPinHash = hashSecret(pPin, newAccount.panicPinSalt);
                newAccount.hasPanicPin = 1;
                secureZero(pPin, sizeof(pPin));
                secureZero(confirmPPin, sizeof(confirmPPin));
                break;
            }
        }
    }

    secureZero(pin, sizeof(pin));
    secureZero(confirmPin, sizeof(confirmPin));

    newAccount.failedAttempts = 0;
    newAccount.balance = 0;
    newAccount.dueBalance = 0;
    newAccount.autoSavingsEnabled = 0;
    newAccount.savingsPercent = 10;
    newAccount.savingsVault = 0;
    newAccount.savingsGoal = 0;
    newAccount.panicAlert = 0;
    newAccount.active = 1;
    newAccount.transactionCount = 0;

    accounts[accountCount++] = newAccount;
    saveData();

    printf("\nAccount created successfully!\n");
    printf("Your Account ID: %d\n", newAccount.id);
}

void customerDashboard(int index, int panicMode) {
    Account *account = &accounts[index];
    int choice;

    do {
        clearScreen();
        printf("========== DIGITAL BANKING SYSTEM ==========\n");
        printf("Welcome, %s (ID: %d)\n", account->name, account->id);
        printf("Balance: %lld Tk | Due: %lld Tk\n",
               account->balance, account->dueBalance);
        printf("Vault  : %lld Tk (Auto-Savings: %s)\n",
               account->savingsVault,
               account->autoSavingsEnabled ? "ON" : "OFF");
        printf("--------------------------------------------\n");
        printf("1. Deposit Money (Auto-Settles Due)\n");
        printf("2. Withdraw Money\n");
        printf("3. Check Balance & Due\n");
        printf("4. Account Information\n");
        printf("5. Send Money\n");
        printf("6. Mobile Recharge\n");
        printf("7. Pay Bills\n");
        printf("8. Auto-Savings Vault (ON/OFF)\n");
        printf("9. Transaction History\n");
        printf("10. Mini Statement\n");
        printf("11. Last Transaction Receipt\n");
        printf("12. Change PIN\n");
        printf("13. Logout\n");
        printf("--------------------------------------------\n");

        choice = (int)readNumber("Enter Your Choice: ");
        clearScreen();

        switch (choice) {
            case 1: depositMoney(account); break;
            case 2: withdrawMoney(account); break;
            case 3: showBalance(account); break;
            case 4: showAccountInfo(account); break;
            case 5:
                sendMoney(account, panicMode);
                if (panicMode && !account->active) {
                    pauseScreen();
                    return;
                }
                break;
            case 6: mobileRecharge(account); break;
            case 7: payBill(account); break;
            case 8: manageAutoSavings(account); break;
            case 9: transactionHistory(account); break;
            case 10: miniStatement(account); break;
            case 11: showReceipt(account); break;
            case 12: changePIN(account); break;
            case 13: printf("Logged out successfully!\n"); break;
            default: printf("Invalid choice!\n");
        }

        if (choice != 13 && choice != 8) {
            pauseScreen();
        }

    } while (choice != 13);
}

void loginAccount(void) {
    clearScreen();
    printf("========== CUSTOMER LOGIN ==========\n");

    int id = (int)readNumber("Enter Account ID: ");
    int index = findAccount(id);

    if (index == -1) {
        printf("Account not found!\n");
        return;
    }

    if (!accounts[index].active) {
        printf("Your account is blocked. Contact Admin.\n");
        return;
    }

    char pin[10];
    readMaskedInput("Enter PIN: ", pin, sizeof(pin));

    if (accounts[index].hasPanicPin &&
        hashSecret(pin, accounts[index].panicPinSalt) == accounts[index].panicPinHash) {
        secureZero(pin, sizeof(pin));
        accounts[index].panicAlert = 1;
        getCurrentDateTime(accounts[index].panicAlertTime,
                           sizeof(accounts[index].panicAlertTime));
        saveData();

        printf("\nLogin successful!\n");
        pauseScreen();
        customerDashboard(index, 1);
        return;
    }

    uint64_t enteredHash = hashSecret(pin, accounts[index].pinSalt);
    secureZero(pin, sizeof(pin));

    if (enteredHash != accounts[index].pinHash) {
        accounts[index].failedAttempts++;
        int left = MAX_LOGIN_ATTEMPTS - accounts[index].failedAttempts;

        if (left <= 0) {
            accounts[index].active = 0;
            saveData();
            printf("Too many failed attempts! Your account is blocked. Contact Admin.\n");
        } else {
            saveData();
            printf("Incorrect PIN! Attempts remaining: %d\n", left);
        }
        return;
    }

    accounts[index].failedAttempts = 0;
    saveData();

    printf("\nLogin successful!\n");
    pauseScreen();

    customerDashboard(index, 0);
}
