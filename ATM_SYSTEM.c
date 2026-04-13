#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define MAX_ACCOUNTS 200
#define NAME_LEN 50
#define PHONE_LEN 20
#define DATA_FILE "atm_accounts.dat"
#define LOG_FILE "atm_transactions.log"
#define ADMIN_PIN 2468

typedef struct {
    int accountNo;
    char name[NAME_LEN];
    char phone[PHONE_LEN];
    int pin;
    double balance;
    int active;
    int locked;
    int failedAttempts;
} Account;

void trimNewline(char *s);
void readLine(const char *prompt, char *buffer, int size);
int readIntRange(const char *prompt, int min, int max);
double readDoubleMin(const char *prompt, double min);
int loadAccounts(Account acc[]);
void saveAccounts(Account acc[], int count);
int findAccountIndex(Account acc[], int count, int accountNo);
int generateAccountNo(Account acc[], int count);
void logTransaction(int accountNo, int targetAccount, const char *type, double amount, double balanceAfter);
void createAccount(Account acc[], int *count);
int login(Account acc[], int count);
void userMenu(Account acc[], int count, int index);
void showBalance(Account acc[], int index);
void deposit(Account acc[], int index);
void withdrawMoney(Account acc[], int index);
void transferMoney(Account acc[], int count, int index);
void changePin(Account acc[], int index);
void miniStatement(int accountNo);
void showAllAccounts(Account acc[], int count);
void bankSummary(Account acc[], int count);
void unlockAccount(Account acc[], int count);
void deleteAccount(Account acc[], int count);
void adminMenu(Account acc[], int count);

int main(void) {
    Account accounts[MAX_ACCOUNTS];
    int count = loadAccounts(accounts);
    int choice;

    while (1) {
        printf("\n=================================\n");
        printf("      ATM SIMULATION SYSTEM      \n");
        printf("=================================\n");
        printf("1. Create New Account\n");
        printf("2. User Login\n");
        printf("3. Admin Panel\n");
        printf("4. Exit\n");

        choice = readIntRange("Enter choice: ", 1, 4);

        switch (choice) {
            case 1:
                if (count >= MAX_ACCOUNTS) {
                    printf("Account limit reached.\n");
                } else {
                    createAccount(accounts, &count);
                    saveAccounts(accounts, count);
                }
                break;
            case 2: {
                int index = login(accounts, count);
                if (index != -1) {
                    userMenu(accounts, count, index);
                }
                saveAccounts(accounts, count);
                break;
            }
            case 3:
                adminMenu(accounts, count);
                saveAccounts(accounts, count);
                break;
            case 4:
                saveAccounts(accounts, count);
                printf("Goodbye.\n");
                return 0;
        }
    }
}

void trimNewline(char *s) {
    size_t len = strlen(s);
    if (len && s[len - 1] == '\n') {
        s[len - 1] = '\0';
    }
}

void readLine(const char *prompt, char *buffer, int size) {
    while (1) {
        printf("%s", prompt);
        if (fgets(buffer, size, stdin) == NULL) {
            clearerr(stdin);
            continue;
        }
        trimNewline(buffer);
        if (buffer[0] != '\0') return;
        printf("Input cannot be empty.\n");
    }
}

int readIntRange(const char *prompt, int min, int max) {
    char line[64];
    char *end;
    long val;

    while (1) {
        printf("%s", prompt);
        if (fgets(line, sizeof(line), stdin) == NULL) {
            clearerr(stdin);
            continue;
        }
        trimNewline(line);

        val = strtol(line, &end, 10);
        while (isspace((unsigned char)*end)) end++;

        if (*line != '\0' && *end == '\0' && val >= min && val <= max) {
            return (int)val;
        }
        printf("Enter a valid number in range [%d - %d].\n", min, max);
    }
}

double readDoubleMin(const char *prompt, double min) {
    char line[64];
    char *end;
    double val;

    while (1) {
        printf("%s", prompt);
        if (fgets(line, sizeof(line), stdin) == NULL) {
            clearerr(stdin);
            continue;
        }
        trimNewline(line);

        val = strtod(line, &end);
        while (isspace((unsigned char)*end)) end++;

        if (*line != '\0' && *end == '\0' && val >= min) {
            return val;
        }
        printf("Enter a valid amount greater than or equal to %.2f.\n", min);
    }
}

int loadAccounts(Account acc[]) {
    FILE *fp = fopen(DATA_FILE, "rb");
    int count = 0;

    if (!fp) return 0;

    count = (int)fread(acc, sizeof(Account), MAX_ACCOUNTS, fp);
    fclose(fp);
    return count;
}

void saveAccounts(Account acc[], int count) {
    FILE *fp = fopen(DATA_FILE, "wb");
    if (!fp) {
        printf("Could not save account data.\n");
        return;
    }

    fwrite(acc, sizeof(Account), count, fp);
    fclose(fp);
}

int findAccountIndex(Account acc[], int count, int accountNo) {
    for (int i = 0; i < count; i++) {
        if (acc[i].accountNo == accountNo) return i;
    }
    return -1;
}

int generateAccountNo(Account acc[], int count) {
    int maxNo = 1000;
    for (int i = 0; i < count; i++) {
        if (acc[i].accountNo > maxNo) maxNo = acc[i].accountNo;
    }
    return maxNo + 1;
}

void logTransaction(int accountNo, int targetAccount, const char *type, double amount, double balanceAfter) {
    FILE *fp = fopen(LOG_FILE, "a");
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char stamp[32];

    if (!fp) return;

    strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", t);
    fprintf(fp, "%s | ACC:%d | TYPE:%s | TARGET:%d | AMOUNT:%.2f | BAL:%.2f\n",
            stamp, accountNo, type, targetAccount, amount, balanceAfter);
    fclose(fp);
}

void createAccount(Account acc[], int *count) {
    Account a;
    char pin1[16], pin2[16];

    a.accountNo = generateAccountNo(acc, *count);
    readLine("Enter your name: ", a.name, NAME_LEN);
    readLine("Enter phone number: ", a.phone, PHONE_LEN);

    while (1) {
        readLine("Set 4-digit PIN: ", pin1, sizeof(pin1));
        readLine("Confirm PIN: ", pin2, sizeof(pin2));

        if (strcmp(pin1, pin2) == 0 && strlen(pin1) == 4) {
            int ok = 1;
            for (int i = 0; i < 4; i++) {
                if (!isdigit((unsigned char)pin1[i])) {
                    ok = 0;
                    break;
                }
            }
            if (ok) {
                a.pin = atoi(pin1);
                break;
            }
        }
        printf("PIN mismatch or invalid PIN. Try again.\n");
    }

    a.balance = readDoubleMin("Enter opening balance: ", 0.0);
    a.active = 1;
    a.locked = 0;
    a.failedAttempts = 0;

    acc[*count] = a;
    (*count)++;

    saveAccounts(acc, *count);
    logTransaction(a.accountNo, -1, "ACCOUNT_CREATED", a.balance, a.balance);

    printf("\nAccount created successfully.\n");
    printf("Account No: %d\n", a.accountNo);
}

int login(Account acc[], int count) {
    int accountNo = readIntRange("Enter account number: ", 1001, 99999999);
    int index = findAccountIndex(acc, count, accountNo);
    int attempts;
    int enteredPin;

    if (index == -1 || !acc[index].active) {
        printf("Account not found.\n");
        return -1;
    }

    if (acc[index].locked) {
        printf("Account is locked. Contact admin.\n");
        return -1;
    }

    attempts = 3;
    while (attempts > 0) {
        enteredPin = readIntRange("Enter 4-digit PIN: ", 1000, 9999);

        if (enteredPin == acc[index].pin) {
            acc[index].failedAttempts = 0;
            saveAccounts(acc, count);
            printf("Login successful.\n");
            return index;
        }

        attempts--;
        acc[index].failedAttempts++;
        printf("Wrong PIN. Attempts left: %d\n", attempts);

        if (attempts == 0) {
            acc[index].locked = 1;
            saveAccounts(acc, count);
            printf("Account locked after too many failed attempts.\n");
            return -1;
        }
    }

    return -1;
}

void userMenu(Account acc[], int count, int index) {
    int choice;

    while (1) {
        printf("\n=================================\n");
        printf("Account No: %d | Name: %s\n", acc[index].accountNo, acc[index].name);
        printf("=================================\n");
        printf("1. Balance Check\n");
        printf("2. Deposit\n");
        printf("3. Withdraw\n");
        printf("4. Transfer Money\n");
        printf("5. Change PIN\n");
        printf("6. Mini Statement\n");
        printf("7. Logout\n");

        choice = readIntRange("Enter choice: ", 1, 7);

        switch (choice) {
            case 1:
                showBalance(acc, index);
                break;
            case 2:
                deposit(acc, index);
                saveAccounts(acc, count);
                break;
            case 3:
                withdrawMoney(acc, index);
                saveAccounts(acc, count);
                break;
            case 4:
                transferMoney(acc, count, index);
                saveAccounts(acc, count);
                break;
            case 5:
                changePin(acc, index);
                saveAccounts(acc, count);
                break;
            case 6:
                miniStatement(acc[index].accountNo);
                break;
            case 7:
                printf("Logged out.\n");
                return;
        }
    }
}

void showBalance(Account acc[], int index) {
    printf("Current balance: %.2f\n", acc[index].balance);
}

void deposit(Account acc[], int index) {
    double amount = readDoubleMin("Enter deposit amount: ", 0.01);
    acc[index].balance += amount;
    logTransaction(acc[index].accountNo, -1, "DEPOSIT", amount, acc[index].balance);
    printf("Deposit successful. New balance: %.2f\n", acc[index].balance);
}

void withdrawMoney(Account acc[], int index) {
    double amount = readDoubleMin("Enter withdraw amount: ", 0.01);

    if (amount > acc[index].balance) {
        printf("Insufficient balance.\n");
        return;
    }

    acc[index].balance -= amount;
    logTransaction(acc[index].accountNo, -1, "WITHDRAW", amount, acc[index].balance);
    printf("Withdrawal successful. New balance: %.2f\n", acc[index].balance);
}

void transferMoney(Account acc[], int count, int index) {
    int targetNo = readIntRange("Enter target account number: ", 1001, 99999999);
    int targetIndex = findAccountIndex(acc, count, targetNo);
    double amount;

    if (targetIndex == -1 || !acc[targetIndex].active) {
        printf("Target account not found.\n");
        return;
    }

    if (targetIndex == index) {
        printf("You cannot transfer to your own account.\n");
        return;
    }

    amount = readDoubleMin("Enter transfer amount: ", 0.01);

    if (amount > acc[index].balance) {
        printf("Insufficient balance.\n");
        return;
    }

    acc[index].balance -= amount;
    acc[targetIndex].balance += amount;

    logTransaction(acc[index].accountNo, acc[targetIndex].accountNo, "TRANSFER_OUT", amount, acc[index].balance);
    logTransaction(acc[targetIndex].accountNo, acc[index].accountNo, "TRANSFER_IN", amount, acc[targetIndex].balance);

    printf("Transfer successful.\n");
    printf("Your new balance: %.2f\n", acc[index].balance);
}

void changePin(Account acc[], int index) {
    int oldPin, newPin, confirmPin;

    oldPin = readIntRange("Enter current PIN: ", 1000, 9999);
    if (oldPin != acc[index].pin) {
        printf("Wrong current PIN.\n");
        return;
    }

    newPin = readIntRange("Enter new 4-digit PIN: ", 1000, 9999);
    confirmPin = readIntRange("Confirm new 4-digit PIN: ", 1000, 9999);

    if (newPin != confirmPin) {
        printf("PIN mismatch.\n");
        return;
    }

    acc[index].pin = newPin;
    printf("PIN changed successfully.\n");
    logTransaction(acc[index].accountNo, -1, "PIN_CHANGED", 0.0, acc[index].balance);
}

void miniStatement(int accountNo) {
    FILE *fp = fopen(LOG_FILE, "r");
    char line[512];
    char token[32];
    int found = 0;

    if (!fp) {
        printf("No transaction history found.\n");
        return;
    }

    sprintf(token, "| ACC:%d |", accountNo);

    printf("\n----------- MINI STATEMENT -----------\n");
    while (fgets(line, sizeof(line), fp)) {
        if (strstr(line, token)) {
            printf("%s", line);
            found = 1;
        }
    }
    fclose(fp);

    if (!found) {
        printf("No transactions found.\n");
    }
    printf("-------------------------------------\n");
}

void showAllAccounts(Account acc[], int count) {
    printf("\n---------------------------------------------------------------\n");
    printf("ACC NO     NAME                 BALANCE      STATUS     LOCKED\n");
    printf("---------------------------------------------------------------\n");

    for (int i = 0; i < count; i++) {
        if (!acc[i].active) continue;
        printf("%-10d %-20s %-12.2f %-10s %-7s\n",
               acc[i].accountNo,
               acc[i].name,
               acc[i].balance,
               acc[i].active ? "ACTIVE" : "INACTIVE",
               acc[i].locked ? "YES" : "NO");
    }

    printf("---------------------------------------------------------------\n");
}

void bankSummary(Account acc[], int count) {
    int activeCount = 0;
    int lockedCount = 0;
    double totalBalance = 0.0;

    for (int i = 0; i < count; i++) {
        if (!acc[i].active) continue;
        activeCount++;
        totalBalance += acc[i].balance;
        if (acc[i].locked) lockedCount++;
    }

    printf("\nBank Summary\n");
    printf("Active Accounts : %d\n", activeCount);
    printf("Locked Accounts : %d\n", lockedCount);
    printf("Total Balance   : %.2f\n", totalBalance);
}

void unlockAccount(Account acc[], int count) {
    int accountNo = readIntRange("Enter account number to unlock: ", 1001, 99999999);
    int index = findAccountIndex(acc, count, accountNo);

    if (index == -1 || !acc[index].active) {
        printf("Account not found.\n");
        return;
    }

    acc[index].locked = 0;
    acc[index].failedAttempts = 0;
    printf("Account unlocked successfully.\n");
}

void deleteAccount(Account acc[], int count) {
    int accountNo = readIntRange("Enter account number to delete: ", 1001, 99999999);
    int index = findAccountIndex(acc, count, accountNo);
    char confirm[8];

    if (index == -1 || !acc[index].active) {
        printf("Account not found.\n");
        return;
    }

    readLine("Type YES to confirm delete: ", confirm, sizeof(confirm));
    if (strcmp(confirm, "YES") != 0) {
        printf("Delete cancelled.\n");
        return;
    }

    acc[index].active = 0;
    acc[index].locked = 1;
    printf("Account deleted successfully.\n");
    logTransaction(accountNo, -1, "ACCOUNT_DELETED", 0.0, acc[index].balance);
}

void adminMenu(Account acc[], int count) {
    int code = readIntRange("Enter admin PIN: ", 1000, 9999);
    int choice;

    if (code != ADMIN_PIN) {
        printf("Wrong admin PIN.\n");
        return;
    }

    while (1) {
        printf("\n============= ADMIN PANEL =============\n");
        printf("1. View All Accounts\n");
        printf("2. Unlock Account\n");
        printf("3. Delete Account\n");
        printf("4. Bank Summary\n");
        printf("5. Back\n");

        choice = readIntRange("Enter choice: ", 1, 5);

        switch (choice) {
            case 1:
                showAllAccounts(acc, count);
                break;
            case 2:
                unlockAccount(acc, count);
                saveAccounts(acc, count);
                break;
            case 3:
                deleteAccount(acc, count);
                saveAccounts(acc, count);
                break;
            case 4:
                bankSummary(acc, count);
                break;
            case 5:
                return;
        }
    }
}