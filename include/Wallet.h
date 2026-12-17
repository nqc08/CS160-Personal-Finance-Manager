#ifndef WALLET_H
#define WALLET_H

#include "DynamicArray.h"

#include<string>
using namespace std;

struct Wallet {
    string id, name;
    long long balance{};

    bool operator == (const Wallet &other) const { return id == other.id; }
};

extern DynamicArray<Wallet> walletList;

void add_new_wallet(DynamicArray<Wallet> &walletList);

void rename_wallet(DynamicArray<Wallet> &walletList);

void delete_wallet(DynamicArray<Wallet> &walletList);

int find_index_by_name(DynamicArray<Wallet> &walletList, const string &name);

int find_index_by_ID(DynamicArray<Wallet> &walletList, const string &id);

void display_wallets(const DynamicArray<Wallet> &walletList);

long long total_balance(const DynamicArray<Wallet> &walletList);

#endif