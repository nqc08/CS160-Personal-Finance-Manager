#include "../include/RecurringTransaction.h"
#include "../include/Wallet.h"
#include "../include/Income.h"
#include "../include/Expense.h"
#include "../include/display.h"

#include "../include/StringUtils.h"
#include <ctime>
#include <iostream>
#include <limits>
#include <sstream>
using namespace std;

DynamicArray<RecurringTransaction> recurringList;

Date current_date() {
    time_t now = time(0);
    tm *local = localtime(&now);
    if (local == nullptr) return Date();
    return Date(local->tm_mday, local->tm_mon + 1, local->tm_year + 1900);
}

int find_recurring_index(const string &id) {
    for (int i = 0; i < recurringList.size; i++) {
        if (recurringList[i].id == id) return i;
    }
    return -1;
}

static bool valid_schedule(const RecurringTransaction &r) {
    if (!IsValidID(r.id) || r.transaction.amount <= 0) return false;
    if (!is_valid_date(r.startDate)) return false;
    if (!r.hasEndDate) return true;
    return is_valid_date(r.endDate) && compare_dates(r.startDate, r.endDate) <= 0;
}

static int source_index(const Transaction &t) {
    if (t.isIncome) return find_index_by_ID(inSource, t.srcID);
    return find_index_by_ID(expCategory, t.srcID);
}

static bool valid_configuration(const RecurringTransaction &r) {
    return valid_schedule(r) &&
           find_index_by_ID(walletList, r.transaction.walletID) != -1 &&
           source_index(r.transaction) != -1;
}

bool add_recurring_transaction(const RecurringTransaction &r) {
    if (!valid_configuration(r) || find_recurring_index(r.id) != -1) return false;
    RecurringTransaction copy = r;
    copy.lastGeneratedMonth = 0;
    copy.lastGeneratedYear = 0;
    recurringList.push_back(copy);
    return true;
}

bool update_recurring_transaction(const RecurringTransaction &replacement) {
    int index = find_recurring_index(replacement.id);
    if (index == -1 || !valid_configuration(replacement)) return false;

    // Keep the saved cycle even if the amount, wallet or dates change.
    RecurringTransaction &saved = recurringList[index];
    saved.transaction = replacement.transaction;
    saved.startDate = replacement.startDate;
    saved.hasEndDate = replacement.hasEndDate;
    saved.endDate = replacement.endDate;
    return true;
}

bool remove_recurring_transaction(const string &id) {
    int index = find_recurring_index(id);
    if (index == -1) return false;
    if (recurringList.size == 1) {
        // remove() can shrink a one-slot DynamicArray to zero capacity.
        DynamicArray<RecurringTransaction> empty;
        recurringList.swap(empty);
    } else {
        recurringList.remove(index);
    }
    return true;
}

RecurringStatus recurring_status(const RecurringTransaction &r, const Date &today) {
    if (!is_valid_date(today) || !valid_schedule(r)) return INVALID_SCHEDULE;
    if (compare_dates(today, r.startDate) < 0) return NOT_STARTED;
    if (r.hasEndDate && compare_dates(today, r.endDate) > 0) return ENDED;

    // A clock change must never move the saved cycle backwards.
    if (r.lastGeneratedYear > today.y ||
        (r.lastGeneratedYear == today.y && r.lastGeneratedMonth > today.m))
        return FUTURE_MARKER;
    if (r.lastGeneratedYear == today.y && r.lastGeneratedMonth == today.m)
        return ALREADY_POSTED;

    const Transaction &t = r.transaction;
    int wallet = find_index_by_ID(walletList, t.walletID);
    if (wallet == -1) return MISSING_WALLET;
    if (source_index(r.transaction) == -1) return MISSING_SOURCE;
    // Check the limits before record_transaction changes the balance.
    long long balance = walletList[wallet].balance;
    if (t.isIncome && balance > numeric_limits<long long>::max() - t.amount)
        return BALANCE_LIMIT;
    if (!t.isIncome && balance < numeric_limits<long long>::min() + t.amount)
        return BALANCE_LIMIT;
    return DUE;
}

static bool post_if_due(RecurringTransaction &r, const Date &today) {
    if (recurring_status(r, today) != DUE) return false;
    Transaction payment = r.transaction;
    payment.date = today;
    if (!record_transaction(payment, transList)) return false;
    r.lastGeneratedMonth = today.m;
    r.lastGeneratedYear = today.y;
    return true;
}

int process_recurring_transactions(const Date &today) {
    int generated = 0;
    for (int i = 0; i < recurringList.size; i++) {
        if (post_if_due(recurringList[i], today)) generated++;
    }
    return generated;
}

static string status_text(RecurringStatus status) {
    switch (status) {
        case NOT_STARTED: return "Not started";
        case ENDED: return "Ended";
        case FUTURE_MARKER: return "Check system date";
        case ALREADY_POSTED: return "Posted this month";
        case MISSING_WALLET: return "Wallet missing";
        case MISSING_SOURCE: return "Source or category missing";
        case BALANCE_LIMIT: return "Amount exceeds balance limits";
        case DUE: return "Due now";
        default: return "Invalid date or schedule";
    }
}

static bool needs_attention(RecurringStatus status) {
    return status == MISSING_WALLET || status == MISSING_SOURCE ||
           status == FUTURE_MARKER || status == BALANCE_LIMIT ||
           status == INVALID_SCHEDULE;
}

static void explain_block(const RecurringTransaction &r, RecurringStatus status) {
    cout << "Skipped " << r.id << ": " << status_text(status) << ". ";
    if (status == MISSING_WALLET || status == MISSING_SOURCE)
        cout << "Edit the schedule to select an existing account or category.";
    else if (status == BALANCE_LIMIT)
        cout << "Check the amount and wallet balance.";
    else
        cout << "Check the computer date and schedule dates.";
    cout << '\n';
}

int report_blocked_schedules(const Date &today) {
    int blocked = 0;
    for (int i = 0; i < recurringList.size; i++) {
        const RecurringTransaction &r = recurringList[i];
        RecurringStatus status = recurring_status(r, today);
        if (needs_attention(status)) {
            explain_block(r, status);
            blocked++;
        }
    }
    return blocked;
}

static void print_date(const Date &date) {
    cout << date.d << '/' << date.m << '/' << date.y;
}

static void show_schedule(const RecurringTransaction &r, const Date &today) {
    const Transaction &t = r.transaction;
    int wallet = find_index_by_ID(walletList, t.walletID);
    int source = source_index(t);
    string walletName = "[Deleted] " + t.walletID;
    string sourceName = "[Deleted] " + t.srcID;
    if (wallet != -1) walletName = walletList[wallet].name;
    if (source != -1)
        sourceName = t.isIncome ? inSource[source].name : expCategory[source].name;

    cout << r.id << " | " << (t.isIncome ? "Income" : "Expense")
         << " | " << t.amount << " | " << walletName << " | " << sourceName
         << " | " << t.note << '\n';
    cout << "Start: ";
    print_date(r.startDate);
    if (r.hasEndDate) {
        cout << " | End: ";
        print_date(r.endDate);
    } else {
        cout << " | No end date";
    }
    cout << " | Last generated: ";
    if (r.lastGeneratedMonth == 0) cout << "Never";
    else cout << r.lastGeneratedMonth << '/' << r.lastGeneratedYear;
    cout << " | Status: " << status_text(recurring_status(r, today)) << "\n\n";
}

static void show_schedules() {
    clearScreen();
    cout << separate << "MONTHLY TRANSACTIONS\n";
    if (recurringList.size == 0) cout << "No recurring transactions.\n";
    Date today = current_date();
    for (int i = 0; i < recurringList.size; i++)
        show_schedule(recurringList[i], today);
    cout << separate;
}

// Read a complete answer so leftover input cannot become a menu command.
static bool read_number(const string &prompt, long long &value) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) return false;
    istringstream input(line);
    char extra;
    if (!(input >> value) || input >> extra) {
        cout << "Enter one whole number.\n";
        return false;
    }
    return true;
}

static bool read_date(const string &prompt, Date &date) {
    cout << prompt << " (dd mm yyyy): ";
    string line;
    if (!getline(cin, line)) return false;
    istringstream input(line);
    char extra;
    if (!(input >> date.d >> date.m >> date.y) || input >> extra ||
        !is_valid_date(date)) {
        cout << "Enter a valid calendar date.\n";
        return false;
    }
    return true;
}

static bool read_period(RecurringTransaction &r) {
    if (!read_date("Start date", r.startDate)) return false;
    long long end;
    if (!read_number("Has end date? (1 = yes, 0 = no): ", end)) return false;
    if (end != 0 && end != 1) {
        cout << "Choose 1 or 0.\n";
        return false;
    }
    r.hasEndDate = end == 1;
    r.endDate = Date();
    if (!r.hasEndDate) return true;
    if (!read_date("End date", r.endDate)) return false;
    if (compare_dates(r.endDate, r.startDate) < 0) {
        cout << "End date cannot be before the start date.\n";
        return false;
    }
    return true;
}

static bool read_accounts(Transaction &t) {
    if (walletList.size == 0) {
        cout << "Create a wallet first.\n";
        return false;
    }
    int count = t.isIncome ? inSource.size : expCategory.size;
    if (count == 0) {
        if (t.isIncome) cout << "Create an income source first.\n";
        else cout << "Create an expense category first.\n";
        return false;
    }

    cout << "Available wallets:\n";
    for (int i = 0; i < walletList.size; i++)
        cout << "  " << walletList[i].name << '\n';
    cout << "Wallet name: ";
    string name;
    if (!getline(cin, name)) return false;
    NormalizeName(name);
    int wallet = find_index_by_name(walletList, name);
    if (wallet == -1) {
        cout << "Wallet not found.\n";
        return false;
    }
    t.walletID = walletList[wallet].id;

    cout << (t.isIncome ? "Income sources:\n" : "Expense categories:\n");
    for (int i = 0; i < count; i++) {
        if (t.isIncome) cout << "  " << inSource[i].name << '\n';
        else cout << "  " << expCategory[i].name << '\n';
    }
    cout << (t.isIncome ? "Income source name: " : "Expense category name: ");
    if (!getline(cin, name)) return false;
    NormalizeName(name);
    int source = t.isIncome ? find_index_by_name(inSource, name)
                            : find_index_by_name(expCategory, name);
    if (source == -1) {
        cout << (t.isIncome ? "Income source not found.\n" : "Expense category not found.\n");
        return false;
    }
    t.srcID = t.isIncome ? inSource[source].id : expCategory[source].id;
    return true;
}

static bool read_details(RecurringTransaction &r) {
    long long type;
    if (!read_number("Type (1 = income, 2 = expense): ", type)) return false;
    if (type != 1 && type != 2) {
        cout << "Invalid type.\n";
        return false;
    }
    Transaction &t = r.transaction;
    t.isIncome = type == 1;
    if (!read_accounts(t)) return false;
    if (!read_number("Amount: ", t.amount)) return false;
    if (t.amount <= 0) {
        cout << "Amount must be positive.\n";
        return false;
    }
    cout << "Description: ";
    if (!getline(cin, t.note)) return false;
    return read_period(r);
}

static bool post_configured_schedule(RecurringTransaction &r) {
    Date today = current_date();
    RecurringStatus status = recurring_status(r, today);
    if (needs_attention(status)) explain_block(r, status);
    return post_if_due(r, today);
}

static bool create_schedule(bool &posted) {
    cout << "ADD MONTHLY TRANSACTION\nRecurring ID: ";
    RecurringTransaction r;
    if (!getline(cin, r.id)) return false;
    if (!IsValidID(r.id)) {
        cout << "Enter an ID without spaces.\n";
        return false;
    }
    if (find_recurring_index(r.id) != -1) {
        cout << "Recurring ID already exists.\n";
        return false;
    }
    if (!read_details(r)) return false;
    if (!add_recurring_transaction(r)) {
        cout << "Could not add schedule.\n";
        return false;
    }
    posted = post_configured_schedule(recurringList[recurringList.size - 1]);
    cout << "Recurring transaction added.\n";
    return true;
}

static int select_schedule() {
    show_schedules();
    if (recurringList.size == 0) return -1;
    cout << "Recurring ID: ";
    string id;
    if (!getline(cin, id)) return -1;
    int index = find_recurring_index(id);
    if (index == -1) cout << "Recurring ID not found.\n";
    return index;
}

static bool confirm_change(const string &action) {
    long long answer;
    if (read_number(action + " (1 = yes, 0 = cancel): ", answer) && answer == 1)
        return true;
    cout << "No changes made.\n";
    return false;
}

static bool edit_schedule(bool &posted) {
    int index = select_schedule();
    if (index == -1) return false;

    RecurringTransaction edited = recurringList[index];
    cout << "Enter new details for " << edited.id << ". Past payments stay unchanged.\n";
    if (!read_details(edited)) return false;
    show_schedule(edited, current_date());
    if (!confirm_change("Save changes?")) return false;
    if (!update_recurring_transaction(edited)) {
        cout << "Could not update schedule.\n";
        return false;
    }
    posted = post_configured_schedule(recurringList[index]);
    cout << "Schedule updated.\n";
    return true;
}

static bool delete_schedule() {
    int index = select_schedule();
    if (index == -1) return false;
    const RecurringTransaction &r = recurringList[index];
    show_schedule(r, current_date());
    cout << "Past transactions and balances will stay unchanged.\n";
    if (!confirm_change("Remove this schedule?")) return false;
    if (!remove_recurring_transaction(r.id)) return false;
    cout << "Schedule removed.\n";
    return true;
}

bool recurring_menu(bool &posted) {
    posted = false;
    clearScreen();
    cout << separate << "RECURRING TRANSACTIONS\n"
         << "1. Add monthly transaction\n"
         << "2. View recurring transactions\n"
         << "3. Edit a schedule\n"
         << "4. Remove a schedule\n"
         << "0. Back\n";
    long long option;
    if (!read_number("Choose: ", option)) return false;
    if (option == 1) return create_schedule(posted);
    if (option == 3) return edit_schedule(posted);
    if (option == 4) return delete_schedule();
    if (option == 2) show_schedules();
    else if (option != 0) cout << "Invalid option.\n";
    return false;
}
