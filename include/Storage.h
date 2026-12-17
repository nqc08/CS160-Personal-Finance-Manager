#ifndef STORAGE_H
#define STORAGE_H

#include "Wallet.h"
#include "Income.h"
#include "Expense.h"
#include "DynamicArray.h"
#include "RecurringTransaction.h"
#include "StringUtils.h"

enum class LoadStatus {
    SUCCESS,
    NO_FILE,
    INVALID_FILE,
    OPEN_ERROR
};

enum class ReturnType {
    SUCCESS,
    CANCELLED,
    FAILED
};

enum class BackupType {
    AUTO,
    MANUAL
};

bool SaveData(
    const DynamicArray<Wallet>& wallets,
    const DynamicArray<IncomeSource>& sources,
    const DynamicArray<ExpenseCategory>& categories,
    const DynamicArray<Transaction>& transactions,
    const DynamicArray<RecurringTransaction>& recurring
);

LoadStatus LoadData(
    DynamicArray<Wallet>& wallets,
    DynamicArray<IncomeSource>& sources,
    DynamicArray<ExpenseCategory>& categories,
    DynamicArray<Transaction>& transactions,
    DynamicArray<RecurringTransaction>& recurring
);

bool CreateManualBackup();

bool DisplayBackupList();

ReturnType LoadBackupManual(
    DynamicArray<Wallet>& wallets,
    DynamicArray<IncomeSource>& sources,
    DynamicArray<ExpenseCategory>& categories,
    DynamicArray<Transaction>& transactions,
    DynamicArray<RecurringTransaction>& recurring
);

#endif
