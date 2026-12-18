#include "../include/RecurringTransaction.h"
#include "../include/Wallet.h"
#include "../include/Income.h"
#include "../include/Expense.h"
#include "../include/display.h"

#include "../include/StringUtils.h"
#include <ctime>
#include <iostream>
#include <limits>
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

int process_recurring_transactions(const Date &today) {
    if (!is_valid_date(today)) return 0;
    int generated = 0;
    for (int i = 0; i < recurringList.size; i++) {
        RecurringTransaction &r = recurringList[i];
        if (recurring_status(r, today) != DUE) continue;
        Transaction t = r.transaction;
        t.date = today;
        // Missing wallets or sources/categories are skipped without marking the month.
        if (record_transaction(t, transList)) {
            r.lastGeneratedMonth = today.m;
            r.lastGeneratedYear = today.y;
            generated++;
        }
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

void recurring_menu() {
    clearScreen();
    cout << separate;
    cout << "RECURRING TRANSACTIONS\n1. Add monthly transaction\n2. View recurring transactions\n0. Back\nChoose: ";
    int option;
    if (!(cin >> option)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input.\n";
        return;
    }
    if (option == 0) return;
    if (option == 2) {
        show_schedules();
        return;
    }
    if (option != 1) { cout << "Invalid option.\n"; return; }
    clearScreen();
    cout << separate;
    cout << "ADD MONTHLY TRANSACTION\n";
    RecurringTransaction r;
    int type, end;
    string walletName, sourceName;
    cout << "Recurring ID: ";
    if (!(cin >> r.id)) return;
    cout << "Type (1 = income, 2 = expense): ";
    if (!(cin >> type) || (type != 1 && type != 2)) {
        cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid type.\n"; return;
    }
    r.transaction.isIncome = type == 1;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cout << "Wallet name: "; getline(cin, walletName);
    cout << (type == 1 ? "Income source name: " : "Expense category name: "); getline(cin, sourceName);
    int w = find_index_by_name(walletList, walletName);
    int s = type == 1 ? find_index_by_name(inSource, sourceName) : find_index_by_name(expCategory, sourceName);
    if (w == -1 || s == -1) { cout << "Wallet or source/category does not exist.\n"; return; }
    r.transaction.walletID = walletList[w].id;
    r.transaction.srcID = type == 1 ? inSource[s].id : expCategory[s].id;
    cout << "Amount: ";
    if (!(cin >> r.transaction.amount)) {
        cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid amount.\n"; return;
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cout << "Description: "; getline(cin, r.transaction.note);
    cout << "Start date (dd mm yyyy): ";
    if (!(cin >> r.startDate.d >> r.startDate.m >> r.startDate.y)) {
        cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid date.\n"; return;
    }
    cout << "Has end date? (1 = yes, 0 = no): ";
    if (!(cin >> end) || (end != 0 && end != 1)) {
        cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid option.\n"; return;
    }
    r.hasEndDate = end == 1;
    if (r.hasEndDate) {
        cout << "End date (dd mm yyyy): ";
        if (!(cin >> r.endDate.d >> r.endDate.m >> r.endDate.y)) {
            cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid date.\n"; return;
        }
    }
    if (add_recurring_transaction(r)) cout << "Recurring transaction added.\n";
    else cout << "Not added: check ID uniqueness, positive amount, and valid start/end dates.\n";
    cout << separate;
}
