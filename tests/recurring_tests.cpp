#include "../include/RecurringTransaction.h"
#include "../include/Wallet.h"
#include "../include/Income.h"
#include "../include/Expense.h"
#include "../include/Storage.h"
#include <fstream>
#include <cstdint>
#include <cassert>
#include <limits>
#include <iostream>

RecurringTransaction make_record(const string &id, bool income) {
    RecurringTransaction r;
    r.id = id;
    r.transaction.isIncome = income;
    r.transaction.walletID = "W1";
    r.transaction.srcID = income ? "S1" : "C1";
    r.transaction.amount = 100;
    r.transaction.note = "Monthly test";
    r.startDate = Date(15, 11, 2026);
    return r;
}

void test_schedule_status() {
    RecurringTransaction r = make_record("leap", false);
    r.startDate = Date(29, 2, 2024);
    r.hasEndDate = true;
    r.endDate = Date(1, 3, 2024);

    assert(recurring_status(r, Date()) == INVALID_SCHEDULE);
    assert(recurring_status(r, Date(28, 2, 2024)) == NOT_STARTED);
    assert(recurring_status(r, r.startDate) == DUE);
    assert(recurring_status(r, r.endDate) == DUE);
    assert(recurring_status(r, Date(2, 3, 2024)) == ENDED);

    r.lastGeneratedMonth = 3;
    r.lastGeneratedYear = 2024;
    assert(recurring_status(r, r.startDate) == FUTURE_MARKER);
    assert(recurring_status(r, r.endDate) == ALREADY_POSTED);

    r = make_record("missing", false);
    r.transaction.srcID = "deleted";
    assert(recurring_status(r, r.startDate) == MISSING_SOURCE);
    r.transaction.walletID = "deleted";
    assert(recurring_status(r, r.startDate) == MISSING_WALLET);

    r = make_record("one-day", true);
    r.hasEndDate = true;
    r.endDate = r.startDate;
    assert(recurring_status(r, r.startDate) == DUE);
    r.endDate.d--;
    assert(recurring_status(r, r.startDate) == INVALID_SCHEDULE);

    // Looking at a schedule must never post a payment.
    assert(transList.size == 0);
    assert(recurringList.size == 0);
    assert(walletList[0].balance == 1000);
}

void test_schedule_changes() {
    Date today(15, 11, 2026);
    RecurringTransaction original = make_record("pay", true);
    assert(!update_recurring_transaction(original));
    assert(!remove_recurring_transaction("missing"));
    assert(add_recurring_transaction(original));
    assert(process_recurring_transactions(today) == 1);

    RecurringTransaction edit = make_record("pay", false);
    edit.transaction.amount = 60;
    edit.transaction.note = "Lunch";
    edit.lastGeneratedYear = 2099;
    edit.lastGeneratedMonth = 12;
    assert(update_recurring_transaction(edit));
    assert(recurringList[0].lastGeneratedMonth == 11);
    assert(recurringList[0].lastGeneratedYear == 2026);
    assert(process_recurring_transactions(today) == 0);
    assert(transList.size == 1);
    assert(transList[0].isIncome);
    assert(transList[0].amount == 100);
    assert(walletList[0].balance == 1100);

    // A failed edit leaves the valid expense in place.
    edit.transaction.amount = 0;
    assert(!update_recurring_transaction(edit));
    edit.transaction.amount = 500;
    edit.transaction.walletID = "invalid";
    assert(!update_recurring_transaction(edit));
    assert(recurringList[0].transaction.amount == 60);
    assert(recurringList[0].transaction.walletID == "W1");

    assert(SaveData(walletList, inSource, expCategory, transList, recurringList));
    assert(LoadData(walletList, inSource, expCategory, transList, recurringList)
           == LoadStatus::SUCCESS);
    assert(process_recurring_transactions(today) == 0);
    assert(process_recurring_transactions(Date(1, 12, 2026)) == 1);
    assert(transList.size == 2);
    assert(!transList[1].isIncome);
    assert(transList[1].note == "Lunch");
    assert(walletList[0].balance == 1040);

    assert(remove_recurring_transaction("pay"));
    assert(recurringList.size == 0);
    assert(recurringList.cap > 0);
    assert(process_recurring_transactions(Date(1, 1, 2027)) == 0);
    assert(walletList[0].balance == 1040);
    assert(transList.size == 2);

    // Check that removing a middle entry keeps its neighbors accessible.
    assert(add_recurring_transaction(make_record("A", true)));
    assert(add_recurring_transaction(make_record("B", false)));
    assert(add_recurring_transaction(make_record("C", true)));
    assert(remove_recurring_transaction("B"));
    assert(find_recurring_index("A") == 0);
    assert(find_recurring_index("C") == 1);
    assert(find_recurring_index("B") == -1);
}

int main(int argc, char *argv[]) {
    Wallet w; w.id = "W1"; w.name = "Cash"; w.balance = 1000;
    walletList.push_back(w);
    IncomeSource s; s.id = "S1"; s.name = "Salary"; inSource.push_back(s);
    ExpenseCategory c; c.id = "C1"; c.name = "Food"; expCategory.push_back(c);

    test_schedule_status();
    assert(is_valid_date(Date(29, 2, 2024)));
    assert(!is_valid_date(Date(29, 2, 2026)));
    assert(!is_valid_date(Date(31, 4, 2026)));
    assert(!is_valid_date(Date(1, 13, 2026)));
    assert(!is_valid_date(Date(0, 1, 2026)));
    assert(compare_dates(Date(31, 12, 2026), Date(1, 1, 2027)) < 0);

    if (argc == 2 && string(argv[1]) == "--changes") {
        test_schedule_changes();
        return 0;
    }

    // Seed an unprocessed record to exercise the real application's startup path.
    if (argc == 2 && string(argv[1]) == "--seed-startup") {
        RecurringTransaction pending = make_record("startup", true);
        pending.startDate = Date(1, 1, 2020);
        assert(add_recurring_transaction(pending));
        assert(SaveData(walletList, inSource, expCategory, transList, recurringList));
        return 0;
    }

    RecurringTransaction income = make_record("R1", true);
    assert(add_recurring_transaction(income));
    assert(!add_recurring_transaction(income)); // Duplicate ID.
    RecurringTransaction invalid = make_record("bad", true);
    assert(find_recurring_index("R1") == 0);
    assert(find_recurring_index("R2") == -1);
    assert(!add_recurring_transaction(make_record("", true)));
    assert(!add_recurring_transaction(make_record("two words", true)));
    assert(!add_recurring_transaction(make_record("R\t2", false)));
    assert(recurringList.size == 1);

    invalid.transaction.amount = 0;
    assert(!add_recurring_transaction(invalid));
    invalid.transaction.amount = -1;
    assert(!add_recurring_transaction(invalid));
    invalid = make_record("bad", true);
    invalid.startDate = Date(31, 11, 2026);
    assert(!add_recurring_transaction(invalid));
    invalid = make_record("bad", true);
    invalid.hasEndDate = true;
    invalid.endDate = Date(14, 11, 2026);
    assert(!add_recurring_transaction(invalid));
    invalid = make_record("bad", true);
    invalid.transaction.walletID = "missing";
    assert(!add_recurring_transaction(invalid));
    invalid = make_record("bad", true);
    invalid.transaction.srcID = "missing";
    assert(!add_recurring_transaction(invalid));

    // An unsafe posting must remain eligible for a later attempt.
    Date firstDay(15, 11, 2026);
    walletList[0].balance = numeric_limits<long long>::max() - 99;
    assert(recurring_status(income, firstDay) == BALANCE_LIMIT);
    assert(process_recurring_transactions(firstDay) == 0);
    assert(recurringList[0].lastGeneratedMonth == 0);
    assert(transList.size == 0);
    walletList[0].balance--;
    assert(recurring_status(income, firstDay) == DUE);

    RecurringTransaction debit = make_record("limit", false);
    walletList[0].balance = numeric_limits<long long>::min() + 99;
    assert(recurring_status(debit, firstDay) == BALANCE_LIMIT);
    walletList[0].balance++;
    assert(recurring_status(debit, firstDay) == DUE);
    walletList[0].balance = 1000;

    assert(process_recurring_transactions(Date(14, 11, 2026)) == 0);
    assert(process_recurring_transactions(Date(15, 11, 2026)) == 1);
    assert(transList.size == 1 && walletList[0].balance == 1100);
    assert(transList[0].date.d == 15 && transList[0].isIncome);
    assert(process_recurring_transactions(Date(21, 11, 2026)) == 0);
    assert(process_recurring_transactions(Date(1, 12, 2026)) == 1);
    assert(process_recurring_transactions(Date(1, 1, 2027)) == 1);
    assert(process_recurring_transactions(Date(1, 12, 2026)) == 0); // Clock moved backwards.
    assert(process_recurring_transactions(Date(31, 2, 2027)) == 0);

    // An expense can run on its end date, but not after it.
    RecurringTransaction expense = make_record("R2", false);
    expense.hasEndDate = true;
    expense.endDate = Date(1, 1, 2027);
    assert(add_recurring_transaction(expense));
    assert(process_recurring_transactions(Date(1, 1, 2027)) == 1);
    assert(!transList[transList.size - 1].isIncome);
    assert(walletList[0].balance == 1200);
    assert(process_recurring_transactions(Date(2, 1, 2027)) == 0);

    // A missing wallet/source is skipped and the month remains unprocessed.
    walletList[0].id = "temporarily-missing";
    assert(process_recurring_transactions(Date(1, 2, 2027)) == 0);
    assert(recurringList[0].lastGeneratedMonth == 1);
    walletList[0].id = "W1";
    inSource[0].id = "temporarily-missing";
    assert(process_recurring_transactions(Date(1, 2, 2027)) == 0);
    inSource[0].id = "S1";
    assert(process_recurring_transactions(Date(1, 2, 2027)) == 1);
    assert(process_recurring_transactions(Date(1, 5, 2027)) == 1); // No backfill.
    assert(process_recurring_transactions(Date(1, 5, 2027)) == 0);
    // Save and reload all lists. Loading must not apply balances a second time.
    const int savedTransactions = transList.size;
    const long long savedBalance = walletList[0].balance;
    assert(SaveData(walletList, inSource, expCategory, transList, recurringList));
    walletList.size = inSource.size = expCategory.size = transList.size = recurringList.size = 0;
    assert(LoadData(walletList, inSource, expCategory, transList, recurringList) == LoadStatus::SUCCESS);
    assert(walletList.size == 1 && inSource.size == 1 && expCategory.size == 1);
    assert(recurringList.size == 2 && transList.size == savedTransactions);
    assert(walletList[0].balance == savedBalance);
    assert(recurringList[0].transaction.note == "Monthly test");
    assert(!recurringList[0].hasEndDate && recurringList[1].hasEndDate);
    assert(process_recurring_transactions(Date(2, 5, 2027)) == 0);
    assert(process_recurring_transactions(Date(1, 6, 2027)) == 1);
    assert(transList.size == savedTransactions + 1);

    // A truncated file is rejected without changing the current in-memory data.
    {
        std::ofstream bad("data/finance.dat", std::ios::binary | std::ios::trunc);
        bad << "PFM";
    }
    assert(LoadData(walletList, inSource, expCategory, transList, recurringList) == LoadStatus::INVALID_FILE);
    assert(transList.size == savedTransactions + 1 && recurringList.size == 2);

    // Old version 1 saves remain readable (no transaction/recurring sections).
    {
        std::ofstream old("data/finance.dat", std::ios::binary | std::ios::trunc);
        old.write("PFMDATA1", 8);
        std::uint32_t version = 1, empty = 0;
        old.write(reinterpret_cast<const char*>(&version), sizeof(version));
        for (int i = 0; i < 3; i++) old.write(reinterpret_cast<const char*>(&empty), sizeof(empty));
    }
    assert(LoadData(walletList, inSource, expCategory, transList, recurringList) == LoadStatus::SUCCESS);
    assert(walletList.size == 0 && transList.size == 0 && recurringList.size == 0);
    assert(SaveData(walletList, inSource, expCategory, transList, recurringList));
    assert(LoadData(walletList, inSource, expCategory, transList, recurringList) == LoadStatus::SUCCESS);
    std::cout << "Recurring logic and storage checks passed.\n";
}
