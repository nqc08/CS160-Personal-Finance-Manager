#include "../include/Storage.h"

#include <algorithm>
#include <limits>
#include <fstream>
#include <string>
#include <filesystem>
#include <system_error>
#include <cstdint>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <iostream>

namespace fs = std::filesystem;

constexpr std::uint32_t MAX_STRING_BYTES = 1024u * 1024u;

static bool WriteString (std::ofstream& out, const std::string& str) {
    if (str.size() > MAX_STRING_BYTES)
        return false;
    std::uint32_t length = static_cast<std::uint32_t>(str.size());

    out.write(reinterpret_cast<const char*>(&length), sizeof(length));
    if (!out)
        return false;

    if (length > 0)
        out.write(str.data(), static_cast<std::streamsize>(length));
    return static_cast<bool>(out);
}

static bool ReadString (std::ifstream& in, std::string& str) {
    std::uint32_t length{};

    in.read(reinterpret_cast<char*>(&length), sizeof(length));
    if (!in)
        return false;

    if (length > MAX_STRING_BYTES)
        return false;

    std::string temp(length, '\0');

    if (length > 0)
        in.read(&temp[0], static_cast<std::streamsize>(length));
    if (!in)
        return false;

    str.swap(temp);
    return true;
}

static bool WriteWallet (std::ofstream& out, const Wallet& w) {
    if (!IsValidID(w.id))
        return false;
    if (!WriteString(out, w.id))
        return false;

    if (!IsValidName(w.name))
        return false;
    if (!WriteString(out, w.name))
        return false;

    out.write(reinterpret_cast<const char*>(&w.balance), sizeof(w.balance));
    if (!out)
        return false;

    return static_cast<bool>(out);
}

static bool ReadWallet (std::ifstream& in, Wallet& w) {
    Wallet temp;

    if (!ReadString(in, temp.id))
        return false;
    if (!ReadString(in, temp.name))
        return false;

    in.read(reinterpret_cast<char*>(&temp.balance), sizeof(temp.balance));
    if (!in)
        return false;

    if (!IsValidID(temp.id))
        return false;
    if (!IsValidName(temp.name))
        return false;

    w = temp;
    return true;
}

static bool WriteIncomeSource(std::ofstream& out, const IncomeSource& source) {
    if (!IsValidID(source.id))
        return false;
    if (!WriteString(out, source.id))
        return false;

    if (!IsValidName(source.name))
        return false;
    if (!WriteString(out, source.name))
        return false;

    return static_cast<bool>(out);
}

static bool ReadIncomeSource(std::ifstream& in, IncomeSource& source) {
    IncomeSource temp;

    if (!ReadString(in, temp.id))
        return false;
    if (!ReadString(in, temp.name))
        return false;
    if (!in)
        return false;

    if (!IsValidID(temp.id))
        return false;
    if (!IsValidName(temp.name))
        return false;

    source = temp;
    return true;
}


static bool WriteExpenseCategory(std::ofstream& out, const ExpenseCategory& category) {
    if (!IsValidID(category.id))
        return false;
    if (!WriteString(out, category.id))
        return false;

    if (!IsValidName(category.name))
        return false;
    if (!WriteString(out, category.name))
        return false;

    return static_cast<bool>(out);
}

static bool ReadExpenseCategory(std::ifstream& in, ExpenseCategory& category) {
    ExpenseCategory temp;

    if (!ReadString(in, temp.id))
        return false;
    if (!ReadString(in, temp.name))
        return false;

    if (!in)
        return false;

    if (!IsValidID(temp.id))
        return false;
    if (!IsValidName(temp.name))
        return false;

    category = temp;
    return true;
}

constexpr std::uint32_t MAX_ITEMS = 100000;

static bool WriteCount(std::ofstream& out, int count) {
    if (count < 0 ||
        static_cast<std::uint32_t>(count) > MAX_ITEMS
        )
        return false;
    std::uint32_t value = static_cast<std::uint32_t>(count);
    out.write(reinterpret_cast<const char*>(&value), sizeof(value));
    return static_cast<bool>(out);
}

static bool ReadCount(std::ifstream& in, std::uint32_t& count) {
    in.read(reinterpret_cast<char*>(&count), sizeof(count));
    if (!in)
        return false;
    if (count > MAX_ITEMS)
        return false;
    return true;
}

static bool WriteDate(std::ofstream& out, const Date& date) {
    out.write(reinterpret_cast<const char*>(&date.d), sizeof(date.d));
    out.write(reinterpret_cast<const char*>(&date.m), sizeof(date.m));
    out.write(reinterpret_cast<const char*>(&date.y), sizeof(date.y));
    return static_cast<bool>(out);
}

static bool ReadDate(std::ifstream& in, Date& date) {
    in.read(reinterpret_cast<char*>(&date.d), sizeof(date.d));
    in.read(reinterpret_cast<char*>(&date.m), sizeof(date.m));
    in.read(reinterpret_cast<char*>(&date.y), sizeof(date.y));
    return static_cast<bool>(in);
}

static bool WriteTransaction(std::ofstream& out, const Transaction& t) {
    int type = t.isIncome ? 1 : 0;
    if (!WriteDate(out, t.date))
        return false;
    out.write(reinterpret_cast<const char*>(&type), sizeof(type));

    if (!IsValidID(t.srcID) ||
        !IsValidID(t.walletID)
        )
        return false;
    if (!WriteString(out, t.srcID) ||
        !WriteString(out, t.walletID) ||
        !WriteString(out, t.note)
        )
        return false;

    out.write(reinterpret_cast<const char*>(&t.amount), sizeof(t.amount));
    return static_cast<bool>(out);
}

static bool ReadTransaction(std::ifstream& in, Transaction& t) {
    int type = -1;
    if (!ReadDate(in, t.date))
        return false;
    in.read(reinterpret_cast<char*>(&type), sizeof(type));
    if (!in || (type != 0 && type != 1))
        return false;

    t.isIncome = type == 1;
    if (!ReadString(in, t.srcID) ||
        !ReadString(in, t.walletID) ||
        !ReadString(in, t.note)
        )
        return false;
    if (!IsValidID(t.srcID) ||
        !IsValidID(t.walletID)
        )
        return false;

    in.read(reinterpret_cast<char*>(&t.amount), sizeof(t.amount));
    return in && t.amount > 0 && is_valid_date(t.date);
}

static bool WriteRecurring(std::ofstream& out, const RecurringTransaction& r) {
    Transaction t = r.transaction;
    t.date = r.startDate;

    if (!IsValidID(r.id))
        return false;
    if (!WriteString(out, r.id) ||
        !WriteTransaction(out, t)
        )
        return false;

    if (!WriteDate(out, r.startDate) ||
        !WriteDate(out, r.endDate)
        )
        return false;

    int hasEnd = r.hasEndDate ? 1 : 0;
    out.write(reinterpret_cast<const char*>(&hasEnd), sizeof(hasEnd));
    out.write(reinterpret_cast<const char*>(&r.lastGeneratedMonth), sizeof(r.lastGeneratedMonth));
    out.write(reinterpret_cast<const char*>(&r.lastGeneratedYear), sizeof(r.lastGeneratedYear));
    return static_cast<bool>(out);
}

static bool ReadRecurring(std::ifstream& in, RecurringTransaction& r) {
    if (!ReadString(in, r.id) ||
        !ReadTransaction(in, r.transaction)
        )
        return false;

    if (!ReadDate(in, r.startDate) ||
        !ReadDate(in, r.endDate)
        )
        return false;

    int hasEnd = -1;
    in.read(reinterpret_cast<char*>(&hasEnd), sizeof(hasEnd));
    in.read(reinterpret_cast<char*>(&r.lastGeneratedMonth), sizeof(r.lastGeneratedMonth));
    in.read(reinterpret_cast<char*>(&r.lastGeneratedYear), sizeof(r.lastGeneratedYear));

    if (!in ||
        (hasEnd != 0 && hasEnd != 1) ||
        !IsValidID(r.id) ||
        !is_valid_date(r.startDate)
        )
        return false;

    r.hasEndDate = hasEnd == 1;
    if (r.hasEndDate &&
        (!is_valid_date(r.endDate) ||
            compare_dates(r.endDate, r.startDate) < 0)
        )
        return false;

    bool neverGenerated = r.lastGeneratedMonth == 0 &&
                          r.lastGeneratedYear == 0;
    bool validMonth = r.lastGeneratedMonth >= 1 &&
                      r.lastGeneratedMonth <= 12 &&
                      r.lastGeneratedYear >= 1;
    return neverGenerated || validMonth;
}

static bool BackupList(
    DynamicArray<fs::path>& backups,
    const std::string& backupType = "_"
    ) {
    std::error_code ec;
    if (!fs::exists("data/Backups", ec)) {
        if (ec) {
            std::cerr << "Could not find directory";
            return false;
        }
        return true;
    }

    ec.clear();

    if (!fs::is_directory("data/Backups", ec) || ec) {
        std::cerr << "Could not find directory";
        return false;
    }

    fs::directory_iterator it{"data/Backups", ec};
    if (ec) {
        std::cerr << "Error creating backup files.\n";
        return false;
    }

    const fs::directory_iterator end;
    while (it != end) {
        const fs::path filename = it->path();
        bool isRegular = it->is_regular_file(ec);
        if (ec) {
            std::cerr << "Cannot inspect backup entry: "
                      << ec.message() << '\n';
            return false;
        }

        std::string baseName = it->path().filename().string();

        if (isRegular && it->path().extension() == ".bak" &&
            baseName.find(backupType) != std::string::npos
            )
            backups.push_back(it->path());

        it.increment(ec);
        if (ec) {
            std::cerr << "Error scanning source directory: " << ec.message() << '\n';
            return false;
        }
    }
    return true;
}

static std::string GenerateBackupFilename(BackupType type) {
    std::string backupFilename;
    if (type == BackupType::AUTO)
        backupFilename = "auto";
    else
        backupFilename = "manual";

    auto now = std::chrono::system_clock::now();
    std::time_t now_c = std::chrono::system_clock::to_time_t(now);

    std::ostringstream name;
    name << "backup_"
         << std::put_time(std::localtime(&now_c), "%Y%m%d_%H%M%S_")
         << backupFilename
         << ".bak";
    return name.str();
}

static bool CreateBackupFile(BackupType type, const fs::path& filePath) {
    std::string candidate = GenerateBackupFilename(type);
    fs::path parent = "data/Backups";
    std::error_code ec;
    fs::create_directories(parent, ec);
    if (ec) {
        std::cerr << "Error creating directory: "
                  << ec.message() << '\n';
        return false;
    }

    ec.clear();

    if (!fs::is_directory(parent, ec) || ec) {
        std::cerr << "Path does not exist.\n";
        return false;
    }

    fs::path backupPath = parent / candidate;

    const std::string baseName = backupPath.stem().string();
    const std::string extension = backupPath.extension().string();
    int cnt{};

    bool exists = fs::exists(backupPath, ec);
    if (ec) {
        std::cerr << "Cannot inspect destination path: "
                  << ec.message() << '\n';
        return false;
    }

    while (exists) {
        cnt++;
        backupPath.replace_filename(
            baseName + "_" + std::to_string(cnt) + extension
        );
        exists = fs::exists(backupPath, ec);
        if (ec) {
            std::cerr << "Cannot inspect destination path: "
                      << ec.message() << '\n';
            return false;
        }
    }

    if (!fs::exists(filePath, ec) || ec) {
        std::cerr << "Source file does not exist or cannot be accessed.\n";
        return false;
    }

    ec.clear();

    if (!fs::is_regular_file(filePath, ec) || ec) {
        std::cerr << "Source file is not a regular file.\n";
        return false;
    }

    ec.clear();

    if (!fs::copy_file(filePath, backupPath, ec) || ec) {
        std::cerr << "Cannot copy\n";
        return false;
    }
    return true;
}

static int FindOldestBackupIndex(const DynamicArray<fs::path>& backups) {
    if (backups.size == 0)
        return -1;
    int index{0};
    for (int i{1}; i < backups.size; i++)
        if (backups[index].filename().string() > backups[i].filename().string())
            index = i;
    return index;
}

static bool CleanupOldBackup() {
    DynamicArray<fs::path> backupFilesAuto;
    DynamicArray<fs::path> backupFilesManual;

    if (!BackupList(backupFilesAuto, "_auto"))
        return false;
    if (!BackupList(backupFilesManual, "_manual"))
        return false;

    std::error_code ec;

    while (backupFilesAuto.size > 10) {
        int index = FindOldestBackupIndex(backupFilesAuto);
        bool removed = fs::remove(backupFilesAuto[index], ec);
        if (ec) {
            std::cerr << "Error deleting backup file: " << ec.message() << '\n';
            return false;
        }

        if (removed)
            backupFilesAuto.remove(index);
        else
            return false;
    }

    while (backupFilesManual.size > 10) {
        int index = FindOldestBackupIndex(backupFilesManual);
        bool removed = fs::remove(backupFilesManual[index], ec);
        if (ec) {
            std::cerr << "Error deleting backup file: " << ec.message() << '\n';
            return false;
        }

        if (removed)
            backupFilesManual.remove(index);
        else
            return false;
    }

    return true;
}

bool CreateManualBackup() {
    const fs::path filePath = "data/finance.dat";

    std::error_code ec;
    if (!fs::exists(filePath, ec) || ec) {
        std::cerr << "File is not exist.\n";
        return false;
    }

    ec.clear();

    if (!fs::is_regular_file(filePath, ec) || ec) {
        std::cerr << "File is not a regular file.\n";
        return false;
    }

    ec.clear();

    if (CreateBackupFile(BackupType::MANUAL, filePath)) {
        std::cout << "Backup file successfully created.\n";
        CleanupOldBackup();
    }
    else {
        std::cerr << "Cannot create backup file.\n";
        return false;
    }
    return true;
}

bool SaveData(
    const DynamicArray<Wallet>& wallets,
    const DynamicArray<IncomeSource>& sources,
    const DynamicArray<ExpenseCategory>& categories,
    const DynamicArray<Transaction>& transactions,
    const DynamicArray<RecurringTransaction>& recurring
) {
    const fs::path tempPath = "data/finance.tmp";
    const fs::path finalPath = "data/finance.dat";

    std::error_code ec;

    std::ofstream out(tempPath, std::ios::binary | std::ios::trunc);
    if (!out.is_open())
        return false;

    auto fail = [&]() -> bool {
        out.close();
        fs::remove(tempPath, ec);
        return false;
    };

    constexpr char magic[8] = {'P', 'F', 'M', 'D', 'A', 'T', 'A', '1'};
    out.write(magic, sizeof(magic));

    constexpr std::uint32_t version = 2;
    out.write(reinterpret_cast<const char*>(&version), sizeof(version));
    if (!out)
        return fail();

    if (!WriteCount(out, wallets.size))
        return fail();
    for (int i{}; i < wallets.size; i++)
        if (!WriteWallet(out, wallets[i]))
            return fail();

    if (!WriteCount(out, sources.size))
        return fail();
    for (int i{}; i < sources.size; i++)
        if (!WriteIncomeSource(out, sources[i]))
            return fail();

    if (!WriteCount(out, categories.size))
        return fail();
    for (int i{}; i < categories.size; i++)
        if (!WriteExpenseCategory(out, categories[i]))
            return fail();

    if (!WriteCount(out, transactions.size))
        return fail();
    for (int i = 0; i < transactions.size; i++)
        if (!WriteTransaction(out, transactions[i]))
            return fail();

    if (!WriteCount(out, recurring.size))
        return fail();
    for (int i = 0; i < recurring.size; i++)
        if (!WriteRecurring(out, recurring[i]))
            return fail();

    out.flush();
    if (!out)
        return fail();

    out.close();
    if (!out) {
        fs::remove(tempPath, ec);
        return false;
    }

    bool backupCreated = false;

    if (fs::exists(finalPath, ec)) {
        if (CreateBackupFile(BackupType::AUTO, finalPath)) {
            backupCreated = true;
        }
        else {
            std::cerr << "Warning: Automatic backup failed. "
                      << "Continuing with primary save.\n";
        }
    }

    if (ec) {
        std::cerr << "Cannot inspect primary data file: "
                  << ec.message() << '\n';
        return false;
    }

    fs::rename(tempPath, finalPath, ec);
    if (ec) {
        std::error_code cleanupError;
        fs::remove(tempPath, cleanupError);
        return false;
    }

    if (backupCreated && !CleanupOldBackup())
        std::cerr << "Error deleting backup file \n";
    return true;
}

static LoadStatus LoadDataFromFile(
    const fs::path& filePath,
    DynamicArray<Wallet>& wallets,
    DynamicArray<IncomeSource>& sources,
    DynamicArray<ExpenseCategory>& categories,
    DynamicArray<Transaction>& transactions,
    DynamicArray<RecurringTransaction>& recurring
) {
    std::error_code ec;
    bool fileExists = fs::exists(filePath, ec);
    if (ec)
        return LoadStatus::OPEN_ERROR;
    if (!fileExists)
        return LoadStatus::NO_FILE;

    bool isRegularFile = fs::is_regular_file(filePath, ec);
    if (ec || !isRegularFile)
        return LoadStatus::OPEN_ERROR;

    std::ifstream in(filePath, std::ios::binary);

    if (!in.is_open())
        return LoadStatus::OPEN_ERROR;

    DynamicArray<Wallet> tempWallets;
    DynamicArray<IncomeSource> tempSources;
    DynamicArray<ExpenseCategory> tempCategories;
    DynamicArray<Transaction> tempTransactions;
    DynamicArray<RecurringTransaction> tempRecurring;

    auto fail = [&]() -> LoadStatus {
        return LoadStatus::INVALID_FILE;
    };

    constexpr char expectedMagic[8] = {'P', 'F', 'M', 'D', 'A', 'T', 'A', '1'};
    char magic[8];
    in.read(magic, sizeof(magic));

    if (!in)
        return fail();
    for (int i{}; i < 8; ++i)
        if (magic[i] != expectedMagic[i])
            return fail();

    std::uint32_t version{};
    in.read(reinterpret_cast<char*>(&version), sizeof(version));

    if (!in || (version != 1 && version != 2))
        return fail();

    std::uint32_t count{};

    if (!ReadCount(in, count))
        return fail();
    for (std::uint32_t i{}; i < count; ++i) {
        Wallet w;
        if (!ReadWallet(in, w)) return fail();
        tempWallets.push_back(w);
    }

    if (!ReadCount(in, count))
        return fail();
    for (std::uint32_t i{}; i < count; ++i) {
        IncomeSource source;
        if (!ReadIncomeSource(in, source)) return fail();
        tempSources.push_back(source);
    }

    if (!ReadCount(in, count))
        return fail();
    for (std::uint32_t i{}; i < count; ++i) {
        ExpenseCategory category;
        if (!ReadExpenseCategory(in, category)) return fail();
        tempCategories.push_back(category);
    }

    if (version == 2) {
        if (!ReadCount(in, count))
            return fail();
        for (std::uint32_t i = 0; i < count; i++) {
            Transaction t;
            if (!ReadTransaction(in, t)) return fail();
            tempTransactions.push_back(t);
        }
        if (!ReadCount(in, count))
            return fail();
        for (std::uint32_t i = 0; i < count; i++) {
            RecurringTransaction r;
            if (!ReadRecurring(in, r))
                return fail();
            for (int j = 0; j < tempRecurring.size; j++)
                if (tempRecurring[j].id == r.id)
                    return fail();
            tempRecurring.push_back(r);
        }
    }

    if (in.peek() != std::ifstream::traits_type::eof())
        return fail();

    if (in.bad())
        return fail();

    wallets.swap(tempWallets);
    sources.swap(tempSources);
    categories.swap(tempCategories);
    transactions.swap(tempTransactions);
    recurring.swap(tempRecurring);

    return LoadStatus::SUCCESS;
}

static int FindNewestBackupIndex(const DynamicArray<fs::path>& backups) {
    if (backups.size == 0)
        return -1;
    int index{0};
    for (int i{1}; i < backups.size; i++)
        if (backups[index].filename().string() < backups[i].filename().string())
            index = i;
    return index;
}

static bool RestorePrimaryFile (const fs::path& backupPath) {
    const fs::path finalPath = "data/finance.dat";
    const fs::path tempPath = "data/finance.restore.tmp";

    std::error_code ec;

    if (!fs::copy_file(backupPath, tempPath,
        fs::copy_options::overwrite_existing, ec
        ) || ec) {
        std::cerr << "Cannot copy recovery file: "
                  << ec.message() << '\n';
        return false;
    }

    fs::rename(tempPath, finalPath, ec);
    if (ec) {
        std::cerr << "Cannot restore primary file: "
                  << ec.message() << '\n';

        fs::remove(tempPath, ec);

        return false;
    }
    return true;
}

LoadStatus LoadData(
    DynamicArray<Wallet>& wallets,
    DynamicArray<IncomeSource>& sources,
    DynamicArray<ExpenseCategory>& categories,
    DynamicArray<Transaction>& transactions,
    DynamicArray<RecurringTransaction>& recurring
) {
    const fs::path dataDir = "data";
    const fs::path filePath = dataDir / "finance.dat";

    std::error_code ec;

    bool dirExists = fs::exists(dataDir, ec);

    if (ec)
        return LoadStatus::OPEN_ERROR;
    if (!dirExists) {
        fs::create_directories(dataDir, ec);
        if (ec) return LoadStatus::OPEN_ERROR;
        return LoadStatus::NO_FILE;
    }

    bool isDir = fs::is_directory(dataDir, ec);
    if (ec || !isDir)
        return LoadStatus::OPEN_ERROR;

    const fs::path tempPath = dataDir / "finance.tmp";

    bool foundInvalidFile = false;
    bool foundOpenError = false;

    LoadStatus primaryStatus = LoadDataFromFile(
        filePath,
        wallets,
        sources,
        categories,
        transactions,
        recurring
        );

    if (primaryStatus == LoadStatus::SUCCESS) {
        std::cout << "Loaded data from finance.dat\n";
        return primaryStatus;
    }

    if (primaryStatus == LoadStatus::INVALID_FILE)
        foundInvalidFile = true;

    if (primaryStatus == LoadStatus::OPEN_ERROR)
        foundOpenError = true;

    LoadStatus tempStatus = LoadDataFromFile(
        tempPath,
        wallets,
        sources,
        categories,
        transactions,
        recurring
        );

    if (tempStatus == LoadStatus::SUCCESS) {
        if (!RestorePrimaryFile(tempPath))
            return LoadStatus::OPEN_ERROR;
        std::cout << "Recovered data from temporary finance.tmp\n";
        return LoadStatus::SUCCESS;
    }

    if (tempStatus == LoadStatus::INVALID_FILE)
        foundInvalidFile = true;

    if (tempStatus == LoadStatus::OPEN_ERROR)
        foundOpenError = true;

    DynamicArray<fs::path> backups;
    if (!BackupList(backups))
        return LoadStatus::OPEN_ERROR;
    while (backups.size != 0) {
        int index = FindNewestBackupIndex(backups);
        LoadStatus backupStatus = LoadDataFromFile(
            backups[index],
            wallets,
            sources,
            categories,
            transactions,
            recurring
            );

        if (backupStatus == LoadStatus::SUCCESS) {
            if (!RestorePrimaryFile(backups[index]))
                return LoadStatus::OPEN_ERROR;
            std::cout << "Recovered data from backup:";
            std::cout << backups[index] << "\n";
            return LoadStatus::SUCCESS;
        }

        if (backupStatus == LoadStatus::INVALID_FILE)
            foundInvalidFile = true;

        if (backupStatus == LoadStatus::OPEN_ERROR)
            foundOpenError = true;

        backups.remove(index);
    }

    if (foundOpenError)
        return LoadStatus::OPEN_ERROR;

    if (foundInvalidFile)
        return LoadStatus::INVALID_FILE;

    return LoadStatus::NO_FILE;
}

static void SortPath(DynamicArray<fs::path>& paths) {
    DynamicArray<fs::path> path;
    while (paths.size != 0) {
        int index = FindNewestBackupIndex(paths);
        path.push_back(paths[index]);
        paths.remove(index);
    }
    for (int i{}; i < path.size; i++)
        paths.push_back(path[i]);
}

static void PrintDate(fs::path& path) {
    std::string base = path.stem().string();
    std::cout << base.substr(16, 2) << "h "
              << base.substr(18, 2) << "m "
              << base.substr(20, 2) << "s "
              << base.substr(13, 2) << "/"
              << base.substr(11, 2) << "/"
              << base.substr(7, 4) << "  ";
}

bool DisplayBackupList() {
    DynamicArray<fs::path> backupFilesAuto;
    if (!BackupList(backupFilesAuto, "_auto"))
        return false;
    SortPath(backupFilesAuto);

    DynamicArray<fs::path> backupFilesManual;
    if (!BackupList(backupFilesManual, "_manual"))
        return false;
    SortPath(backupFilesManual);

    if (backupFilesManual.size + backupFilesAuto.size == 0) {
        std::cout << "No backup files available\n";
        return false;
    }

    std::cout << std::internal << std::setfill('=')
              << std::setw(36) << " BACKUP LIST "
              << std::setw(24) << '\n' << '\n';

    std::cout << std::setfill(' ')
              << std::setw(18) << "MANUAL"
              << std::setw(29) << "AUTO"
              << std::setw(13) << '\n';

    std::cout << std::left
              << std::setw(6) << "No."
              << std::setw(24) << "Date / Time"
              << std::setw(6) << "No."
              << std::setw(24) << "Date / Time"
              << '\n';

    std::cout << std::setfill('-') << std::setw(59) << '-';
    std::cout << '\n' << std::setfill(' ');

    int max, min;
    bool autoLarger;
    if (backupFilesManual.size >= backupFilesAuto.size) {
        max = backupFilesManual.size;
        min = backupFilesAuto.size;
        autoLarger = false;
    }
    else {
        max = backupFilesAuto.size;
        min = backupFilesManual.size;
        autoLarger = true;
    }

    for (int i{}; i < min; i++) {
        std::cout << std::setw(6) << i + 1;
        PrintDate(backupFilesManual[i]);
        std::cout << std::setw(6) << i + 1 + backupFilesManual.size;
        PrintDate(backupFilesAuto[i]);
        std::cout << '\n';
    }
    for (int i{min}; i < max; i++)
        if (autoLarger) {
            std::cout << std::setw(30) << ' ';
            std::cout << std::setw(6) << i + 1 + backupFilesManual.size;
            PrintDate(backupFilesAuto[i]);
            std::cout << '\n';
        }
        else {
            std::cout << std::setw(6) << i + 1;
            PrintDate(backupFilesManual[i]);
            std::cout << std::setw(29) << ' ';
            std::cout << '\n';
        }

    return true;
}

ReturnType LoadBackupManual(
    DynamicArray<Wallet>& wallets,
    DynamicArray<IncomeSource>& sources,
    DynamicArray<ExpenseCategory>& categories,
    DynamicArray<Transaction>& transactions,
    DynamicArray<RecurringTransaction>& recurring
) {
    DynamicArray<Wallet> tempWallets;
    DynamicArray<IncomeSource> tempSources;
    DynamicArray<ExpenseCategory> tempCategories;
    DynamicArray<Transaction> tempTransactions;
    DynamicArray<RecurringTransaction> tempRecurring;

    DynamicArray<fs::path> backupFilesAuto;
    if (!BackupList(backupFilesAuto, "_auto"))
        return ReturnType::FAILED;
    SortPath(backupFilesAuto);

    DynamicArray<fs::path> backupFilesManual;
    if (!BackupList(backupFilesManual, "_manual"))
        return  ReturnType::FAILED;
    SortPath(backupFilesManual);

    int i{};
    std::cout << "\nInput 0 to go back to dashboard.\n";
    std::cout << "Choose backup file version (by index): ";
    while (true) {
        if (!(std::cin >> i)) {
            if (std::cin.eof())
                return ReturnType::FAILED;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "\nInvalid index, please choose again: ";
            continue;
        }
        if (i == 0)
            return ReturnType::CANCELLED;
        if (i < 0 || i > backupFilesAuto.size + backupFilesManual.size) {
            std::cout << "\nInvalid index, please choose again: ";
        }
        else
            break;
    }

    std::cout << "Overwrite current data (Y/N): ";
    while (true) {
        char option{};

        if (!(std::cin >> option)) {
            if (std::cin.eof())
                return ReturnType::FAILED;

            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input, please choose again: ";
            continue;
        }

        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        if (option == 'Y' || option == 'y')
            break;

        if (option == 'N' || option == 'n')
            return ReturnType::CANCELLED;

        std::cout << "Invalid input, please choose again: ";
    }

    LoadStatus status;
    if (i <= backupFilesManual.size) {
        status = LoadDataFromFile(
        backupFilesManual[i - 1],
        tempWallets,
        tempSources,
        tempCategories,
        tempTransactions,
        tempRecurring
        );
    }
    else {
        status = LoadDataFromFile(
        backupFilesAuto[i - backupFilesManual.size - 1],
        tempWallets,
        tempSources,
        tempCategories,
        tempTransactions,
        tempRecurring
        );
    }

    if (status == LoadStatus::SUCCESS) {
        if (!SaveData(
            tempWallets,
            tempSources,
            tempCategories,
            tempTransactions,
            tempRecurring
            )) {
            std::cerr << "Cannot save data!\n";
            return ReturnType::FAILED;
            }

        wallets.swap(tempWallets);
        sources.swap(tempSources);
        categories.swap(tempCategories);
        transactions.swap(tempTransactions);
        recurring.swap(tempRecurring);
    }


    switch (status) {
        case LoadStatus::SUCCESS:
            cout << "Backup data loaded successfully!\n";
            return ReturnType::SUCCESS;

        case LoadStatus::NO_FILE:
            cout << "Counter error, missing file.\n";
            return ReturnType::FAILED;

        case LoadStatus::INVALID_FILE:
            cerr << "Backup file is corrupted or invalid!\n";
            return ReturnType::FAILED;

        case LoadStatus::OPEN_ERROR:
            cerr << "Cannot access the backup data directory or save file!\n";
            return ReturnType::FAILED;
    }
    return ReturnType::FAILED;
}