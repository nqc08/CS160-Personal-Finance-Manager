#ifndef RECURRING_TRANSACTION_H
#define RECURRING_TRANSACTION_H

#include "Transaction.h"

struct RecurringTransaction {
    string id;
    Transaction transaction; // Template; its date is replaced when generated.
    Date startDate;
    Date endDate;
    bool hasEndDate;
    int lastGeneratedMonth;
    int lastGeneratedYear;

    RecurringTransaction() : hasEndDate(false), lastGeneratedMonth(0), lastGeneratedYear(0) {
        transaction.isIncome = false;
        transaction.amount = 0;
    }
};

extern DynamicArray<RecurringTransaction> recurringList;

Date current_date();
int find_recurring_index(const string &id);
bool add_recurring_transaction(const RecurringTransaction &record);
bool update_recurring_transaction(const RecurringTransaction &replacement);

bool remove_recurring_transaction(const string &id);

enum RecurringStatus {
    INVALID_SCHEDULE,
    NOT_STARTED,
    ENDED,
    FUTURE_MARKER,
    ALREADY_POSTED,
    MISSING_WALLET,
    MISSING_SOURCE,
    BALANCE_LIMIT,
    DUE
};

RecurringStatus recurring_status(const RecurringTransaction &record, const Date &today);
int process_recurring_transactions(const Date &today);
int report_blocked_schedules(const Date &today);
// Returns true only when a schedule changed.
// posted reports whether this action also recorded a payment.
bool recurring_menu(bool &posted);

#endif
