# C++ Personal Finance Manager

A lightweight, high-performance command-line interface (CLI) application for personal finance management, built entirely from scratch in C++ without relying on STL containers for core data structures.

---

## ✨ Features

* **Custom Memory Management:** Uses the existing template-based `DynamicArray<T>` with manual memory handling (`new[]`/`delete[]`). Pass arrays by reference; do not copy them by value.
* **Wallet Management:** Create, update, rename, and delete wallets with custom tracking IDs and balance updates.
* **Income & Expense Tracking:** Record transactions, update wallet balances, and retain history across restarts.
* **Monthly Recurring Transactions:** Configure income or expenses with a start date and optional end date. Eligible entries are generated once per month at startup or after configuration.
* **Recurring Module Guide:** See [docs/RecurringTransactions.md](docs/RecurringTransactions.md) for data fields, function explanations, and testing instructions.
* **User-Friendly CLI:** Interact with core entities using intuitive names while keeping robust unique IDs under the hood.
* **Safe Input Handling:** Robust input buffer management to prevent stream locking and infinite loops during user interactions.

---

## 📂 Project Structure

```text
CS160-Personal-Finance-Manager/
├── include/
│   ├── DynamicArray.h          # Template dynamic array (new[] / delete[], expand, push_back, remove, swap)
│   ├── Wallet.h                # Wallet struct and wallet CRUD/lookup/total balance API
│   ├── Income.h                # IncomeSource struct and CRUD/lookup API
│   ├── Expense.h               # ExpenseCategory struct and CRUD/lookup API
│   ├── Transaction.h           # Date & Transaction structs, date helpers, record_transaction, CLI
│   ├── RecurringTransaction.h  # RecurringTransaction struct and monthly scheduling API
│   ├── Statistics.h            # PeriodSummary struct and time/wallet/annual statistics API
│   ├── Storage.h               # LoadStatus enum and saveData/loadData prototypes
│   ├── StringUtils.h           # Normalize name and check if ID and name are valid
│   └── display.h               # Console screen clearing, separator, pause, and menu prototypes
├── src/
│   ├── main.cpp                # Application entry point, startup load, recurring run, main menu loop
│   ├── display.cpp             # Dashboard and submenu rendering
│   ├── Wallet.cpp              # Wallet management implementation
│   ├── Income.cpp              # IncomeSource management implementation
│   ├── Expense.cpp             # ExpenseCategory management implementation
│   ├── Transaction.cpp         # Transaction input, calendar validation, balance update, history view
│   ├── RecurringTransaction.cpp# Monthly recurrence validation, generation, and CLI
│   ├── Statistics.cpp          # Time, wallet, annual overview, and income/expense breakdown reporting
│   ├── StringUtils.cpp         # Normalize name and check if ID and name are valid
│   └── Storage.cpp             # Versioned binary serialization (data/finance.dat)
├── tests/
│   ├── recurring_tests.cpp     # Unit & persistence tests for dates, recurring rules, and storage
│   └── run_tests.py            # Automated build/test runner using temporary directories
├── docs/
│   └── RecurringTransactions.md# Detailed specification and guide for recurring transactions
├── CONTRIBUTING.md             # Project Rules
├── README.md                   # Overview, build instructions, and usage guide
```

## 🛠️ Running the Program

### Prerequisites
* A C++ compiler supporting **C++17** or higher (e.g., `g++`, `clang++`, or MSVC).

### Compilation & Execution (Bash Commands)
Open your terminal in the root directory of the project and run the following bash commands to compile and execute the program:

```bash
# Compile all source files together and include the header path
g++ -std=c++17 src/*.cpp -Iinclude -o FinanceManager

# Run the executable:
# On Linux / macOS:
./FinanceManager

# On Windows (Command Prompt / PowerShell):
FinanceManager.exe
```


## 🚀 Usage Guide
* Launch the application to view the main dashboard menu.
* Select options to manage your wallets (e.g., adding a cash or bank account).
* Record your financial transactions, which will automatically update your active wallet balances.
* Follow the interactive CLI prompts to rename or delete entries securely using user-friendly names.


## 📝 License
This project is open-source and available under the MIT License.