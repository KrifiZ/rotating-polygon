#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_NAME_LENGTH 50
#define MAX_SURNAME_LENGTH 50
#define MAX_ADDRESS_LENGTH 100
#define MAX_PESEL_LENGTH 20
#define MAX_REGISTRATION_LENGTH 15
#define MAX_LINE_LENGTH 512
#define ACCOUNTS_FILE "accounts.dat"
#define INSURANCES_FILE "insurances.dat"
#define NEXT_ID_FILE "next_id.dat"
#define INITIAL_ACCOUNT_ID 1
#define PESEL_REQUIRED_LENGTH 11
#define MENU_CREATE_ACCOUNT 1
#define MENU_LIST_ACCOUNTS 2
#define MENU_SEARCH_ACCOUNT 3
#define MENU_DEPOSIT 4
#define MENU_WITHDRAW 5
#define MENU_TRANSFER 6
#define MENU_ADD_INSURANCE 7
#define MENU_EXIT 0
#define SEARCH_BY_NUMBER 1
#define SEARCH_BY_NAME 2
#define SEARCH_BY_SURNAME 3
#define SEARCH_BY_ADDRESS 4
#define SEARCH_BY_PESEL 5
#define CONFIRMATION_YES 'Y'
#define CONFIRMATION_YES_LOWER 'y'
#define MIN_BALANCE 0.0
#define MIN_AMOUNT 0.01

typedef struct {
    int account_number;
    char name[MAX_NAME_LENGTH];
    char surname[MAX_SURNAME_LENGTH];
    char address[MAX_ADDRESS_LENGTH];
    char pesel[MAX_PESEL_LENGTH];
    double balance;
} Account;

typedef struct {
    int account_number;
    char registration_number[MAX_REGISTRATION_LENGTH];
    double price;
} Insurance;

void flush_stdin_line(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
    }
}

int read_line(char *buffer, int size, int *too_long) {
    *too_long = 0;
    if (fgets(buffer, size, stdin) == NULL) {
        buffer[0] = '\0';
        return 0;
    }
    if (strchr(buffer, '\n') != NULL) {
        buffer[strcspn(buffer, "\n")] = '\0';
        return 1;
    }
    {
        int ch = getchar();
        if (ch == '\n' || ch == EOF) {
            return 1;
        }
        while (ch != '\n' && ch != EOF) {
            ch = getchar();
        }
        *too_long = 1;
        buffer[0] = '\0';
        return 0;
    }
}

int read_nonempty_line(const char *prompt, char *buffer, int max_length) {
    int too_long;
    printf("%s", prompt);
    if (!read_line(buffer, max_length, &too_long)) {
        if (too_long) {
            printf("Error: input too long (max %d characters).\n", max_length - 1);
        }
        return 0;
    }
    if (strlen(buffer) == 0) {
        printf("Error: input cannot be empty.\n");
        return 0;
    }
    return 1;
}

int read_integer(const char *prompt, int *value) {
    char buffer[MAX_LINE_LENGTH];
    int too_long;
    printf("%s", prompt);
    if (!read_line(buffer, sizeof(buffer), &too_long)) {
        if (too_long) {
            printf("Error: input too long.\n");
        }
        return 0;
    }
    if (sscanf(buffer, "%d", value) != 1) {
        printf("Error: invalid number.\n");
        return 0;
    }
    return 1;
}

int read_positive_double(const char *prompt, double *value) {
    char buffer[MAX_LINE_LENGTH];
    int too_long;
    printf("%s", prompt);
    if (!read_line(buffer, sizeof(buffer), &too_long)) {
        if (too_long) {
            printf("Error: input too long.\n");
        }
        return 0;
    }
    if (sscanf(buffer, "%lf", value) != 1 || *value < MIN_AMOUNT) {
        printf("Error: invalid or non-positive amount.\n");
        return 0;
    }
    return 1;
}

int ask_confirmation(const char *message) {
    char buffer[MAX_LINE_LENGTH];
    int too_long;
    printf("%s (y/n): ", message);
    if (!read_line(buffer, sizeof(buffer), &too_long)) {
        return 0;
    }
    return (buffer[0] == CONFIRMATION_YES || buffer[0] == CONFIRMATION_YES_LOWER);
}

int is_valid_pesel(const char *pesel) {
    int i;
    if (strlen(pesel) != PESEL_REQUIRED_LENGTH) {
        return 0;
    }
    for (i = 0; i < PESEL_REQUIRED_LENGTH; i++) {
        if (!isdigit((unsigned char)pesel[i])) {
            return 0;
        }
    }
    return 1;
}

int count_records(const char *filename, size_t record_size) {
    FILE *file = fopen(filename, "rb");
    long file_size;
    if (file == NULL) {
        return 0;
    }
    fseek(file, 0, SEEK_END);
    file_size = ftell(file);
    fclose(file);
    return (int)(file_size / (long)record_size);
}

void *load_all_records(const char *filename, size_t record_size, int *count_out) {
    int count = count_records(filename, record_size);
    void *data;
    FILE *file;
    *count_out = 0;
    if (count == 0) {
        return NULL;
    }
    data = malloc(record_size * (size_t)count);
    if (data == NULL) {
        fprintf(stderr, "Error: memory allocation failed\n");
        return NULL;
    }
    file = fopen(filename, "rb");
    if (file == NULL) {
        free(data);
        return NULL;
    }
    if ((int)fread(data, record_size, (size_t)count, file) != count) {
        free(data);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *count_out = count;
    return data;
}

void save_all_records(const char *filename, const void *data,
                      size_t record_size, int count) {
    FILE *file = fopen(filename, "wb");
    if (file == NULL) {
        fprintf(stderr, "Error: cannot write to %s\n", filename);
        return;
    }
    if (count > 0) {
        fwrite(data, record_size, (size_t)count, file);
    }
    fclose(file);
}

void append_record(const char *filename, const void *record, size_t record_size) {
    FILE *file = fopen(filename, "ab");
    if (file == NULL) {
        fprintf(stderr, "Error: cannot write to %s\n", filename);
        return;
    }
    fwrite(record, record_size, 1, file);
    fclose(file);
}

int load_all_accounts(Account **out) {
    int count;
    *out = (Account *)load_all_records(ACCOUNTS_FILE, sizeof(Account), &count);
    return count;
}

void save_all_accounts(Account *accounts, int count) {
    save_all_records(ACCOUNTS_FILE, accounts, sizeof(Account), count);
}

Account *find_account_by_number(Account *accounts, int count, int number) {
    int i;
    for (i = 0; i < count; i++) {
        if (accounts[i].account_number == number) {
            return &accounts[i];
        }
    }
    return NULL;
}

int load_next_account_id(void) {
    FILE *file = fopen(NEXT_ID_FILE, "r");
    int next_id = INITIAL_ACCOUNT_ID;
    if (file != NULL) {
        if (fscanf(file, "%d", &next_id) != 1) {
            next_id = INITIAL_ACCOUNT_ID;
        }
        fclose(file);
    }
    return next_id;
}

void save_next_account_id(int next_id) {
    FILE *file = fopen(NEXT_ID_FILE, "w");
    if (file == NULL) {
        fprintf(stderr, "Error: cannot write to %s\n", NEXT_ID_FILE);
        return;
    }
    fprintf(file, "%d\n", next_id);
    fclose(file);
}

int load_all_insurances(Insurance **out) {
    int count;
    *out = (Insurance *)load_all_records(INSURANCES_FILE, sizeof(Insurance), &count);
    return count;
}

void print_account(const Account *account) {
    printf("  Account #%d\n", account->account_number);
    printf("    Name:    %s\n", account->name);
    printf("    Surname: %s\n", account->surname);
    printf("    Address: %s\n", account->address);
    printf("    PESEL:   %s\n", account->pesel);
    printf("    Balance: %.2f\n", account->balance);
}

void print_insurances_for_account(int account_number,
                                  Insurance *insurances, int count) {
    int i;
    int found = 0;
    printf("    Insurances:\n");
    for (i = 0; i < count; i++) {
        if (insurances[i].account_number == account_number) {
            printf("    - Reg: %s, Price: %.2f\n",
                   insurances[i].registration_number, insurances[i].price);
            found = 1;
        }
    }
    if (!found) {
        printf("      (none)\n");
    }
}

void print_account_full(const Account *acc, Insurance *ins, int ins_count) {
    print_account(acc);
    print_insurances_for_account(acc->account_number, ins, ins_count);
}

Account *load_and_find_account(Account **accounts, int *count, int number) {
    Account *target;
    *count = load_all_accounts(accounts);
    if (*count == 0) {
        printf("No accounts in the database.\n");
        return NULL;
    }
    target = find_account_by_number(*accounts, *count, number);
    if (target == NULL) {
        printf("Error: account #%d not found.\n", number);
    }
    return target;
}

int read_account_data(Account *account) {
    if (!read_nonempty_line("Name: ", account->name, MAX_NAME_LENGTH)) {
        return 0;
    }
    if (!read_nonempty_line("Surname: ", account->surname, MAX_SURNAME_LENGTH)) {
        return 0;
    }
    if (!read_nonempty_line("Address: ", account->address, MAX_ADDRESS_LENGTH)) {
        return 0;
    }
    if (!read_nonempty_line("PESEL (11 digits): ", account->pesel, MAX_PESEL_LENGTH)) {
        return 0;
    }
    if (!is_valid_pesel(account->pesel)) {
        printf("Error: PESEL must be exactly %d digits.\n", PESEL_REQUIRED_LENGTH);
        return 0;
    }
    return 1;
}

void create_account(void) {
    Account new_account;
    int next_id = load_next_account_id();

    memset(&new_account, 0, sizeof(new_account));

    printf("\n=== Create New Account ===\n");
    new_account.account_number = next_id;
    new_account.balance = MIN_BALANCE;

    if (!read_account_data(&new_account)) {
        return;
    }
    if (!ask_confirmation("Create this account?")) {
        printf("Account creation cancelled.\n");
        return;
    }

    append_record(ACCOUNTS_FILE, &new_account, sizeof(Account));
    save_next_account_id(next_id + 1);
    printf("Account #%d created successfully.\n", new_account.account_number);
}

void list_accounts(void) {
    Account *accounts = NULL;
    Insurance *insurances = NULL;
    int acc_count, ins_count, i;

    printf("\n=== All Accounts ===\n");
    acc_count = load_all_accounts(&accounts);
    if (acc_count == 0) {
        printf("No accounts in the database.\n");
        return;
    }
    ins_count = load_all_insurances(&insurances);
    for (i = 0; i < acc_count; i++) {
        print_account_full(&accounts[i], insurances, ins_count);
        printf("\n");
    }
    free(accounts);
    free(insurances);
}

void print_search_menu(void) {
    printf("\n=== Search Account ===\n");
    printf("Search by:\n");
    printf("  %d. Account number\n", SEARCH_BY_NUMBER);
    printf("  %d. Name\n", SEARCH_BY_NAME);
    printf("  %d. Surname\n", SEARCH_BY_SURNAME);
    printf("  %d. Address\n", SEARCH_BY_ADDRESS);
    printf("  %d. PESEL\n", SEARCH_BY_PESEL);
}

const char *get_field_for_search(const Account *acc, int choice) {
    switch (choice) {
        case SEARCH_BY_NAME:    return acc->name;
        case SEARCH_BY_SURNAME: return acc->surname;
        case SEARCH_BY_ADDRESS: return acc->address;
        case SEARCH_BY_PESEL:   return acc->pesel;
        default:                return NULL;
    }
}

int search_by_number(Account *accounts, int acc_count,
                     Insurance *insurances, int ins_count) {
    int number, i, found = 0;
    if (!read_integer("Account number: ", &number)) {
        return 0;
    }
    for (i = 0; i < acc_count; i++) {
        if (accounts[i].account_number == number) {
            print_account_full(&accounts[i], insurances, ins_count);
            found = 1;
        }
    }
    return found;
}

int search_by_text_field(Account *accounts, int acc_count,
                         Insurance *insurances, int ins_count, int choice) {
    char text[MAX_ADDRESS_LENGTH];
    int i, found = 0;
    if (!read_nonempty_line("Search text: ", text, MAX_ADDRESS_LENGTH)) {
        return 0;
    }
    for (i = 0; i < acc_count; i++) {
        const char *field = get_field_for_search(&accounts[i], choice);
        if (field != NULL && strstr(field, text) != NULL) {
            print_account_full(&accounts[i], insurances, ins_count);
            found = 1;
        }
    }
    return found;
}

void search_account(void) {
    Account *accounts = NULL;
    Insurance *insurances = NULL;
    int acc_count, ins_count, choice, found = 0;

    print_search_menu();
    if (!read_integer("Your choice: ", &choice)) {
        return;
    }
    acc_count = load_all_accounts(&accounts);
    if (acc_count == 0) {
        printf("No accounts in the database.\n");
        return;
    }
    ins_count = load_all_insurances(&insurances);

    if (choice == SEARCH_BY_NUMBER) {
        found = search_by_number(accounts, acc_count, insurances, ins_count);
    } else if (choice >= SEARCH_BY_NAME && choice <= SEARCH_BY_PESEL) {
        found = search_by_text_field(accounts, acc_count,
                                     insurances, ins_count, choice);
    } else {
        printf("Error: invalid search option.\n");
    }

    if (!found) {
        printf("No matching accounts found.\n");
    }
    free(accounts);
    free(insurances);
}

void make_deposit(void) {
    Account *accounts = NULL;
    Account *target;
    int acc_count, number;
    double amount;

    printf("\n=== Deposit ===\n");
    if (!read_integer("Account number: ", &number)) {
        return;
    }
    target = load_and_find_account(&accounts, &acc_count, number);
    if (target == NULL) {
        free(accounts);
        return;
    }
    printf("Current balance: %.2f\n", target->balance);
    if (!read_positive_double("Deposit amount: ", &amount)) {
        free(accounts);
        return;
    }
    if (!ask_confirmation("Confirm deposit?")) {
        printf("Deposit cancelled.\n");
        free(accounts);
        return;
    }
    target->balance += amount;
    save_all_accounts(accounts, acc_count);
    printf("New balance: %.2f\n", target->balance);
    free(accounts);
}

void make_withdrawal(void) {
    Account *accounts = NULL;
    Account *target;
    int acc_count, number;
    double amount;

    printf("\n=== Withdrawal ===\n");
    if (!read_integer("Account number: ", &number)) {
        return;
    }
    target = load_and_find_account(&accounts, &acc_count, number);
    if (target == NULL) {
        free(accounts);
        return;
    }
    printf("Current balance: %.2f\n", target->balance);
    if (!read_positive_double("Withdrawal amount: ", &amount)) {
        free(accounts);
        return;
    }
    if (amount > target->balance) {
        printf("Error: insufficient funds.\n");
        free(accounts);
        return;
    }
    if (!ask_confirmation("Confirm withdrawal?")) {
        printf("Withdrawal cancelled.\n");
        free(accounts);
        return;
    }
    target->balance -= amount;
    save_all_accounts(accounts, acc_count);
    printf("New balance: %.2f\n", target->balance);
    free(accounts);
}

int read_transfer_accounts(int *source_num, int *dest_num) {
    if (!read_integer("Source account number: ", source_num)) {
        return 0;
    }
    if (!read_integer("Destination account number: ", dest_num)) {
        return 0;
    }
    if (*source_num == *dest_num) {
        printf("Error: source and destination must differ.\n");
        return 0;
    }
    return 1;
}

void print_transfer_summary(const Account *src, const Account *dst) {
    printf("  Source new balance:      %.2f\n", src->balance);
    printf("  Destination new balance: %.2f\n", dst->balance);
}

void make_transfer(void) {
    Account *accounts = NULL;
    Account *source, *destination;
    int acc_count, src_num, dst_num;
    double amount;

    printf("\n=== Transfer ===\n");
    if (!read_transfer_accounts(&src_num, &dst_num)) {
        return;
    }
    acc_count = load_all_accounts(&accounts);
    if (acc_count == 0) {
        printf("No accounts in the database.\n");
        return;
    }
    source = find_account_by_number(accounts, acc_count, src_num);
    if (source == NULL) {
        printf("Error: source account #%d not found.\n", src_num);
        free(accounts);
        return;
    }
    destination = find_account_by_number(accounts, acc_count, dst_num);
    if (destination == NULL) {
        printf("Error: destination account #%d not found.\n", dst_num);
        free(accounts);
        return;
    }
    printf("Source balance: %.2f\n", source->balance);
    if (!read_positive_double("Transfer amount: ", &amount)) {
        free(accounts);
        return;
    }
    if (amount > source->balance) {
        printf("Error: insufficient funds.\n");
        free(accounts);
        return;
    }
    if (!ask_confirmation("Confirm transfer?")) {
        printf("Transfer cancelled.\n");
        free(accounts);
        return;
    }
    source->balance -= amount;
    destination->balance += amount;
    save_all_accounts(accounts, acc_count);
    printf("Transfer successful.\n");
    print_transfer_summary(source, destination);
    free(accounts);
}

void add_insurance(void) {
    Account *accounts = NULL;
    Insurance new_insurance;
    Account *target;
    int acc_count, number;

    memset(&new_insurance, 0, sizeof(new_insurance));

    printf("\n=== Add Car Insurance ===\n");
    if (!read_integer("Account number: ", &number)) {
        return;
    }
    target = load_and_find_account(&accounts, &acc_count, number);
    if (target == NULL) {
        free(accounts);
        return;
    }
    printf("Account holder: %s %s\n", target->name, target->surname);
    new_insurance.account_number = number;

    if (!read_nonempty_line("Car registration number: ",
                            new_insurance.registration_number,
                            MAX_REGISTRATION_LENGTH)) {
        free(accounts);
        return;
    }
    if (!read_positive_double("Insurance price: ", &new_insurance.price)) {
        free(accounts);
        return;
    }
    if (!ask_confirmation("Confirm adding insurance?")) {
        printf("Insurance cancelled.\n");
        free(accounts);
        return;
    }
    append_record(INSURANCES_FILE, &new_insurance, sizeof(Insurance));
    printf("Insurance added (reg: %s, price: %.2f).\n",
           new_insurance.registration_number, new_insurance.price);
    free(accounts);
}

void print_menu(void) {
    printf("\n===== Banking System =====\n");
    printf("  %d. Create account\n", MENU_CREATE_ACCOUNT);
    printf("  %d. List all accounts\n", MENU_LIST_ACCOUNTS);
    printf("  %d. Search account\n", MENU_SEARCH_ACCOUNT);
    printf("  %d. Deposit\n", MENU_DEPOSIT);
    printf("  %d. Withdraw\n", MENU_WITHDRAW);
    printf("  %d. Transfer\n", MENU_TRANSFER);
    printf("  %d. Add car insurance\n", MENU_ADD_INSURANCE);
    printf("  %d. Exit\n", MENU_EXIT);
    printf("==========================\n");
}

void handle_menu_choice(int choice) {
    switch (choice) {
        case MENU_CREATE_ACCOUNT:  create_account();  break;
        case MENU_LIST_ACCOUNTS:   list_accounts();    break;
        case MENU_SEARCH_ACCOUNT:  search_account();   break;
        case MENU_DEPOSIT:         make_deposit();     break;
        case MENU_WITHDRAW:        make_withdrawal();  break;
        case MENU_TRANSFER:        make_transfer();    break;
        case MENU_ADD_INSURANCE:   add_insurance();    break;
        default: printf("Error: invalid option.\n");   break;
    }
}

int main(void) {
    int choice;
    while (1) {
        print_menu();
        if (!read_integer("Choose option: ", &choice)) {
            continue;
        }
        if (choice == MENU_EXIT) {
            printf("Goodbye.\n");
            return 0;
        }
        handle_menu_choice(choice);
    }
    return 0;
}