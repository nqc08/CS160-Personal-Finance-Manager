#include "../include/display.h"
#include "../include/DynamicArray.h"
#include "../include/Wallet.h"
#include "../include/Income.h"
#include "../include/Expense.h"
#include "../include/Transaction.h"
#include "../include/Storage.h"
#include "../include/RecurringTransaction.h"
#include "../include/Statistics.h"

#include <limits>
#include<iostream>
#include<string>
#include<limits>
#include <filesystem>

using namespace std;

int main() {

    LoadStatus status = LoadData(
        walletList,
        inSource,
        expCategory,
        transList,
        recurringList
    );

    switch (status) {
        case LoadStatus::SUCCESS:
            cout << "Data loaded successfully!\n";
            break;

        case LoadStatus::NO_FILE:
            cout << "First launch detected.\n";
            cout << "Starting with empty data.\n";
            break;

        case LoadStatus::INVALID_FILE:
            cerr << "Save file is corrupted or invalid!\n";
            return 1;

        case LoadStatus::OPEN_ERROR:
            cerr << "Cannot access the data directory or save file!\n";
            return 1;
    }

    auto saveCurrentData = [&]() -> bool {
        if (!SaveData(
            walletList,
            inSource,
            expCategory,
            transList,
            recurringList
        )) {
            cerr << "Warning: Failed to save data!\n";
            return false;
        }
        return true;
    };
    ENTER(false);

    Date today = current_date();
    int generated = process_recurring_transactions(today);
    // Persist transactions and monthly markers together before accepting more input.
    if (generated > 0) {
        if (!saveCurrentData()) return 1;
        cout << "Created " << generated << " recurring transaction(s).\n";
    }
    int blocked = report_blocked_schedules(today);
    if (generated > 0 || blocked > 0) ENTER(0);

    while(true) {
        dashboard();

        int op; 
        cout << "Choose your option: ";
        if (!(cin >> op) || op < 0 || op > 8) {
            if (cin.eof()) break;
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid option\n";
            ENTER(0);
            continue;
        }
        
        if(op == 0) break;

        if(op == 1) {
            menuWallet();

            int opWallet; 
            cout << "Choose your option: "; 
            if (!(cin >> opWallet)) {
                if (cin.eof()) break;
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Invalid option\n";
                ENTER(0);
                continue;
            }

            switch (opWallet) {
                case 0: break;
                case 1: 
                    add_new_wallet(walletList);
                    if (!saveCurrentData()) return 1;
                    ENTER(1);
                    break;
                case 2: 
                    rename_wallet(walletList);
                    if (!saveCurrentData()) return 1;
                    ENTER(0);
                    break; 
                case 3: 
                    delete_wallet(walletList);
                    if (!saveCurrentData()) return 1;
                    ENTER(0);
                    break;
                case 4:
                    display_wallets(walletList);
                    ENTER(1);
                    break;
                default: 
                    cout << "Invalid option\n";
                    ENTER(1);
                    break;
            }
        }

        if(op == 2) {
            menuIncomeSource();

            int opSrc;
            cout << "Choose your option: ";
            if (!(cin >> opSrc)) {
                if (cin.eof()) break;
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Invalid option\n";
                ENTER(0);
                continue;
            }

            switch (opSrc) {
                case 0: break;
                case 1:
                    add_new_source(inSource);
                    if (!saveCurrentData()) return 1;
                    ENTER(0);
                    break; 
                case 2:
                    rename_source(inSource);
                    if (!saveCurrentData()) return 1;
                    ENTER(0);
                    break; 
                case 3:
                    delete_source(inSource);
                    if (!saveCurrentData()) return 1;
                    ENTER(0);
                    break;
                case 4:
                    display_source(inSource);
                    ENTER(1);
                    break;
                default: 
                    cout << "Invalid option\n";
                    ENTER(1);
                    break;
            }
        }

        if(op == 3) {
            menuExpenseCategory();

            int opCate;
            cout << "Choose your option: ";
            if (!(cin >> opCate)) {
                if (cin.eof()) break;
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Invalid option\n";
                ENTER(0);
                continue;
            }

            switch (opCate) {
                case 0: break;
                case 1:
                    add_new_category(expCategory);
                    if (!saveCurrentData()) return 1;
                    ENTER(0);
                    break; 
                case 2: 
                    rename_category(expCategory);
                    if (!saveCurrentData()) return 1;
                    ENTER(0);
                    break; 
                case 3:
                    delete_category(expCategory);
                    if (!saveCurrentData()) return 1;
                    ENTER(0);
                    break;
                case 4: 
                    display_category(expCategory);
                    ENTER(1);
                    break;
                default: 
                    cout << "Invalid option\n";
                    ENTER(1);
                    break;
            }
        }

        if(op == 4) {
            menuTransaction();

            int opTrans;
            cout << "Choose your option: ";
            if (!(cin >> opTrans)) {
                if (cin.eof()) break;
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Invalid option\n";
                ENTER(0);
                continue;
            }

            switch (opTrans) {
                case 0: break;
                case 1:
                    add_new_transaction(transList);
                    if (!saveCurrentData()) return 1;
                    ENTER(0);
                    break;
                case 2: 
                    show_transaction_history(transList); 
                    ENTER(1); 
                    break;
                default: 
                    cout << "Invalid option\n";
                    ENTER(1);
                    break;
            }
        }

        if (op == 5) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            bool posted;
            if (recurring_menu(posted)) {
                if (!saveCurrentData()) return 1;
                if (posted) cout << "Created 1 recurring transaction(s).\n";
            }
            ENTER(0);
        }

        if (op == 6){
            menuStatistics();
            cout << "Choose your option: ";
        
            int opStats;
            if (!(cin >> opStats)){
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Invalid option.\n";
                ENTER(0);
                continue;
            }

            switch (opStats){
                case 0: break;
                case 1: 
                    show_time_stats(); 
                    break;
                case 2:
                    show_wallet_stats();
                    break;
                case 3:
                    show_years_overview();
                    break;
                case 4:
                    show_income_breakdown();
                    break;
                case 5:
                    show_expense_breakdown();
                    break;
                default:
                    cout << "Invalid option.\n";
                    ENTER(1);
                    break;
            }
        }

        if (op == 7) {
            clearScreen();
            if (CreateManualBackup())
                cout << "Manual backup: SUCCESS.\n";
            else
                cout << "Manual backup: FAILED.\n";
            ENTER(true);
        }

        if (op == 8) {
            clearScreen();
            if (!DisplayBackupList()) {
                std::cerr << "Cannot display backup list.\n";
                ENTER(true);
                continue;
            }
            ReturnType backupStatus = LoadBackupManual(walletList,
            inSource,
            expCategory,
            transList,
            recurringList
            );
            if (backupStatus == ReturnType::FAILED) {
                std::cerr << "Cannot load backup.\n";
                ENTER(false);
                continue;
            }
            if (backupStatus == ReturnType::CANCELLED)
                continue;
            ENTER(false);
        }
    }

    if (!saveCurrentData())
        return 1;

    return 0;
}
