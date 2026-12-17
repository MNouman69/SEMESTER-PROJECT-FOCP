#include <iostream>
#include <string>
#include <ctime>
#define NO_MAIN
#include "HASH-WALLETS.cpp"
#include "halving.cpp"
#include "chain.cpp"
#include "mining.cpp"
using namespace std;

wallet wallets[3];

int readNumber() {
    int x;
    while (!(cin >> x)) {
        cin.clear();
        cin.ignore(1000, '\n');
        cout << "Please type a number: ";
    }
    cin.ignore(1000, '\n');
    return x;
}

string readName(string question) {
    string name;
    cout << question;
    getline(cin >> ws, name);
    while (name.back() == ' ') name.pop_back();
    return name;
}

int findWallet(string name) {
    for (int i = 0; i < 3; i++)
        if (wallets[i].owner_name == name) return i;
    return -1;
}

string nameOf(string address) {
    if (address == coinbase_sender)
        return "Reward";
    for (int i = 0; i < 3; i++)
        if (wallets[i].address == address) return wallets[i].owner_name;
    return "Unknown";
}
void printPayment(transactions T) {
    cout << "#" << T.transaction_id << "  "
        << nameOf(T.sender) << " -> " << nameOf(T.receiver)
        << " : " << T.amount << " (fee " << T.fee << ")" << endl;
}

// walk the chain and add up money in and out
long long getBalance(blockchain& chain, string address) {
    long long balance = 0;
    for (block* b = chain.genesis_block; b != nullptr; b = b->next)
        for (int i = 0; i < b->transaction_count; i++) {
            transactions T = b->tx_list[i];
            if (T.receiver == address) balance += T.amount;
            if (T.sender == address) balance -= T.amount + T.fee;
        }
    return balance;
}
struct statistics {
    int blocks = 0;
    int payments = 0;
    long long fees = 0;
    long long attempts = 0;
    double seconds = 0;
};

void showStatistics(statistics s, blockchain& chain,
    string rejected[], int rejectedCount) {
    cout << "\n--- Statistics ---\n";
    cout << "Blocks mined: " << s.blocks << endl;
    cout << "Payments confirmed: " << s.payments << endl;
    cout << "Total fees: " << s.fees << endl;
    cout << "Hash attempts: " << s.attempts << endl;
    if (s.blocks > 0)
        cout << "Average mining time: " << s.seconds / s.blocks << " seconds\n";

    int best = 0;
    for (int i = 1; i < 3; i++)
        if (getBalance(chain, wallets[i].address) >
            getBalance(chain, wallets[best].address))
            best = i;
    cout << "Richest wallet: " << wallets[best].owner_name << endl;

    cout << "Rejected payments: " << rejectedCount << endl;
    for (int i = 0; i < rejectedCount; i++)
        cout << "  " << rejected[i] << endl;
}
struct record {
    int id;
    string from, to;
    int amount, fee;
    string status;    // pending, confirmed or rejected
    string reason;    // only used for rejected
};

int main() {
    wallets[0] = create_wallet("Raheel", 41000, 51000);
    wallets[1] = create_wallet("Nouman", 42000, 52000);
    wallets[2] = create_wallet("Manal", 43000, 53000);

    blockchain chain;
    initChain(chain, 3, 50);
    addGenesisToChain(chain);

    int choice = -1;
    transactions waiting[100];
    int count = 0;
    int nextId = 1;
    string rejected[100];
    int rejectedCount = 0;
    statistics stats;
    record records[300];
    int recordCount = 0;

    while (choice != 0) {
        cout << "\n1. Send money";
        cout << "\n2. Show waiting payments";
        cout << "\n3. Show rejected payments";
        cout << "\n4. Mine a block";
        cout << "\n5. Show balances and blocks";
        cout << "\n6. Block details";
        cout << "\n7. Transaction history";
        cout << "\n8. Statistics";
        cout << "\n9. Payment status";
        cout << "\n10. Verify chain";
        cout << "\n11. Tamper demo";
        cout << "\n0. Exit";
        cout << "\nEnter choice: ";
        choice = readNumber();

        if (choice == 1) {
            string from = readName("Your name: ");
            string to = readName("Send to: ");
            cout << "Amount: ";
            int amount = readNumber();
            cout << "Fee: ";
            int fee = readNumber();

            int s = findWallet(from), r = findWallet(to);
            string reason = "";
            if (s == -1)
                reason = "Sender does not exist";
            else if (r == -1)
                reason = "Receiver does not exist";
            else if (s == r)
                reason = "You cannot send money to yourself";
            else if (amount <= 0)
                reason = "Amount must be more than 0";
            else if (fee < 0)
                reason = "Fee cannot be negative";
            else if (count == 99)
                reason = "Waiting list is full";
            else {
                long long money = getBalance(chain, wallets[s].address);
                for (int i = 0; i < count; i++)   // already promised
                    if (waiting[i].sender == wallets[s].address)
                        money -= waiting[i].amount + waiting[i].fee;
                if ((long long)amount + fee > money)
                    reason = "Not enough balance";
            }

            if (reason == "") {
                int i = count;
                while (i > 0 && waiting[i - 1].fee < fee) {
                    waiting[i] = waiting[i - 1];
                    i--;
                }
                waiting[i].sender = wallets[s].address;
                waiting[i].receiver = wallets[r].address;
                waiting[i].amount = amount;
                waiting[i].fee = fee;
                waiting[i].transaction_id = nextId++;
                waiting[i].timestamp = time(0);
                waiting[i].signature = sign_transaction(waiting[i], wallets[s]);
                count++;
                cout << "Payment added to waiting list\n";
                if (recordCount < 300)
                    records[recordCount++] = { waiting[i].transaction_id, from, to,
                                               amount, fee, "pending", "" };
            }
            else {
                cout << "Rejected: " << reason << endl;
                if (rejectedCount < 100)
                    rejected[rejectedCount++] = reason;
                if (recordCount < 300)
                    records[recordCount++] = { 0, from, to, amount, fee, "rejected", reason };
            }
        }
        else if (choice == 2) {
            if (count == 0)
                cout << "No payments waiting\n";
            for (int i = 0; i < count; i++)
                cout << nameOf(waiting[i].sender) << " -> "
                << nameOf(waiting[i].receiver)
                << " : " << waiting[i].amount
                << " (fee " << waiting[i].fee << ")" << endl;
        }
        else if (choice == 3) {
            cout << "Total rejected: " << rejectedCount << endl;
            for (int i = 0; i < rejectedCount; i++)
                cout << i + 1 << ". " << rejected[i] << endl;
        }
        else if (choice == 4) {
            int m = findWallet(readName("Miner name: "));
            mining_result result;
            if (m == -1)
                cout << "Miner does not exist\n";
            else if (mineBlock(chain, wallets[m].address, waiting, count, result)) {
                stats.blocks++;
                stats.payments += count;
                stats.fees += result.total_fees;
                stats.attempts += result.attempts;
                stats.seconds += result.seconds;
                for (int i = 0; i < count; i++)
                    for (int j = 0; j < recordCount; j++)
                        if (records[j].id == waiting[i].transaction_id)
                            records[j].status = "confirmed";
                count = 0;
            }
            else
                cout << "Mining failed\n";
        }
        else if (choice == 5) {
            for (int i = 0; i < 3; i++)
                cout << wallets[i].owner_name << ": "
                << getBalance(chain, wallets[i].address) << endl;
            printChain(chain);
        }
        else if (choice == 6) {
            cout << "Block number: ";
            block* b = getBlockAt(chain, readNumber());
            if (b == nullptr)
                cout << "No such block\n";
            else {
                cout << "Hash: " << b->hash << endl;
                cout << "Previous: " << b->previous_hash << endl;
                cout << "Merkle root: " << b->merkle_root << endl;
                cout << "Nonce: " << b->nonce << endl;
                for (int i = 0; i < b->transaction_count; i++)
                    printPayment(b->tx_list[i]);
            }
        }
        else if (choice == 7) {
            int w = findWallet(readName("Name: "));
            if (w == -1)
                cout << "Wallet does not exist\n";
            else {
                string a = wallets[w].address;
                cout << "Confirmed:\n";
                for (block* b = chain.genesis_block; b != nullptr; b = b->next)
                    for (int i = 0; i < b->transaction_count; i++)
                        if (b->tx_list[i].sender == a || b->tx_list[i].receiver == a)
                            printPayment(b->tx_list[i]);
                cout << "Pending:\n";
                for (int i = 0; i < count; i++)
                    if (waiting[i].sender == a || waiting[i].receiver == a)
                        printPayment(waiting[i]);
            }
        }
        else if (choice == 8)
            showStatistics(stats, chain, rejected, rejectedCount);
        else if (choice == 9) {
            if (recordCount == 0)
                cout << "No payments yet\n";
            for (int i = 0; i < recordCount; i++) {
                cout << (records[i].id == 0 ? "-" : "#" + to_string(records[i].id))
                    << "  " << records[i].from << " -> " << records[i].to
                    << " : " << records[i].amount << " (fee " << records[i].fee
                    << ")  [" << records[i].status << "]";
                if (records[i].status == "rejected")
                    cout << "  " << records[i].reason;
                cout << endl;
            }
        }
        else if (choice == 10) {
            string message;
            verify_chain(chain.genesis_block, chain.current_difficulty, wallets, 3, message);
            cout << message << endl;
}
        else if (choice == 11)
            tamper_demo(chain.genesis_block, chain.current_difficulty, wallets, 3);
        else if (choice != 0)
            cout << "Wrong choice\n";
    }
    showStatistics(stats, chain, rejected, rejectedCount);
    freeChain(chain);
    return 0;
}