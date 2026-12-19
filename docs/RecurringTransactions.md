# Monthly recurring transactions

## Build and run

From the project root:

```bash
g++ -std=c++17 src/*.cpp -Iinclude -o PersonalFinanceManager
./PersonalFinanceManager
```

C++17 is needed by the existing storage module's `<filesystem>` usage.
The application uses C++ structs, the existing manual dynamic array, `std::string`,
and binary files through `<fstream>`. No STL containers or external libraries were added.

## Using the feature

1. Create a wallet and an income source or expense category using the existing menus.
2. Select dashboard option **5. Recurring Transactions**.
3. Select **1. Add monthly transaction**.
4. Enter a unique recurring ID, type, existing wallet and source/category names,
   positive amount, description, start date, and optional end date.
5. The application checks eligibility, saves the data, and returns to the dashboard
   after Enter. Select option 5 then 2 to view configurations.

Example: configure a salary of 5000000 with wallet Cash, source Salary,
start date 1 November 2026, and no end date. The first eligible opening in
November records 5000000. Opening again that month adds nothing. The first
opening in December creates one new transaction.

At startup the program checks every schedule. Adding or editing a schedule
checks only that schedule. Viewing, cancelling and removing never post money.
Start and end dates are inclusive. Each generated transaction is dated today.
There is no specific payment day or catch-up for months when the application
was not opened. These are simple interpretations of the guide's current-month requirement.
Moving the clock to an earlier month does not cause another generation.

## Editing and removing schedules

Open dashboard option 5, then choose one action.

| Option | Action | What changes |
|---|---|---|
| 1 | Add | Creates a new schedule with a unique ID |
| 2 | View | Lists names, amounts, dates, posting status and the last posted month |
| 3 | Edit | Replaces the selected details after confirmation |
| 4 | Remove | Stops future payments and keeps history |
| 0 | Back | Leaves all schedules unchanged |

For an edit, select the recurring ID and enter the complete replacement
details. The ID stays fixed. Review the preview and enter 1 to save or
0 to cancel. Invalid input or an interrupted edit leaves the old data intact.

For example, suppose December's salary of 500 has posted. Change the salary
to 600 in December. The wallet keeps the original 500 and the December entry
stays in history. The next eligible month uses 600. Editing an unposted
schedule can create a payment immediately if it is due.

Removal requires confirmation. Adding a new schedule after removal starts
with an empty posting history, even if you reuse the old ID. Use Edit to
change an existing payment without losing its monthly marker.

## Reading the status

| Status | Meaning or action |
|---|---|
| Not started | The start date is still ahead |
| Ended | The optional end date has passed |
| Posted this month | No more payments this month |
| Due now | The current period can post |
| Check system date | The last posting belongs to a later month |
| Wallet missing | Edit the schedule and choose an existing wallet |
| Source or category missing | Edit the schedule and select an existing source or category |
| Amount exceeds balance limits | Check the amount and wallet balance before retrying |
| Invalid date or schedule | Check the system date and configured period |

A skipped payment keeps its previous marker. Correcting a blocked schedule
allows another attempt. The balance check covers the individual wallet that
receives the recurring transaction.

## Structure

`include/RecurringTransaction.h` defines:

| Field | Meaning |
|---|---|
| `id` | Unique configuration ID |
| `transaction` | Existing Transaction struct used as a template |
| `startDate` | First eligible date |
| `endDate` | Last eligible date, when enabled |
| `hasEndDate` | Whether an end date is used |
| `lastGeneratedMonth` | Last processed month; initially 0 |
| `lastGeneratedYear` | Corresponding year; initially 0 |

The template stores IDs for wallets and sources/categories, not names.
Its date is unused; the generated copy receives today's date.
`recurringList` is a `DynamicArray<RecurringTransaction>` using the existing
array implementation. Do not copy a DynamicArray by value; pass it by reference.

## Main functions

- `current_date()`: obtains today's local date using `<ctime>`.
- `add_recurring_transaction(record)`: checks the ID, amount, dates, and referenced
  wallet/source/category, then appends a configuration with empty generation markers.
- `process_recurring_transactions(today)`: loops through records, checks date limits
  and generation markers, creates eligible transactions, and returns their count.
  Accepting a date parameter allows tests to use specific months without changing the clock.
- `record_transaction(transaction, transactions)`: validates an ordinary transaction,
  appends it to the supplied list, and increases or decreases its wallet balance.
  Both manual and recurring transactions use this function.
- `recurring_status(record, today)` checks eligibility without changing data.
- `update_recurring_transaction(record)` validates the replacement before
  updating the existing configuration and keeping its generation markers.
- `remove_recurring_transaction(id)` removes only the configuration.
- `recurring_menu(posted)` returns whether to save changes. Its output
  parameter reports whether the action also created a transaction.
- `is_valid_date()` and `compare_dates()`: check calendar dates and compare them.

Processing order:

```text
Load all saved lists
For each recurring configuration:
    Skip if today is before start or after the optional end
    Skip if this month or a later month was already processed
    Copy the template and set its date to today
    Record the transaction and update its wallet
    If successful, mark this month/year as processed
Save all lists together if anything was generated
Show dashboard
```

Missing wallets or sources/categories are skipped and remain unprocessed.
The view identifies deleted references. Historical transactions can still be
viewed after a referenced wallet, source, or category is deleted.

## Storage integration

`SaveData()` and `LoadData()` now accept transaction and recurring arrays in addition
to wallets, sources, and categories. Update other callers to pass all five arrays.

The binary format is version 2. Old version 1 files still load, with empty
transaction and recurring lists. History already lost by the old implementation
cannot be recovered. Save paths remain `data/finance.dat`, relative to where the
program is launched, so consistently run it from the project root.

Strings and dates are written field by field. Transactions, wallet balances,
and generation markers are written to the same temporary file before renaming
it into place. Loading restores balances directly; it does not replay transactions.
If saving generated entries fails, the application exits with an error rather
than continuing to accept transactions with unsaved monthly markers.

## Verification

Run from the project root (Python 3 and g++ required):

```bash
python3 tests/run_tests.py
```

The runner builds the C++ program and tests inside a temporary directory.
It does not overwrite application data in the repository.

The C++ checks cover calendar validation, invalid configuration data, duplicate
IDs, income and expenses, start/end boundaries, indefinite recurrence, monthly
and yearly changes, repeated processing, moving the clock backwards, skipped
months, missing references, persistence, corrupted files, and version 1 loading.

The CLI checks create a recurring income, reopen the application, verify no
same-month duplicate, inspect configuration names and history, verify ordinary
transaction persistence, and test generation of a pending record at startup.

The CLI tests also cover input errors, interrupted edits, cancellation,
removal, creating a new schedule after deletion and repairing a blocked amount.

## Demo checklist

1. Add a wallet and income source. Note the opening balance.
2. Add an income starting today. Verify one payment in history.
3. Restart and check that the balance stays the same.
4. Edit the amount. Verify that this month's history stays unchanged.
5. Cancel removal, then confirm removal. Check history again after restart.

## Limits

There is no missed-month backfill. A deleted wallet, source or category
can still appear in older history. Avoid assigning its ID to a different
entity because historical entries use IDs to look up names.
