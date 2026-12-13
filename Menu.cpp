#include <iostream>
#include <string>
#include <ctime>
#include "wallets.h"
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

// position of a wallet by owner name, -1 if not found
int findWallet(string name) {
    for (int i = 0; i < 3; i++)
        if (wallets[i].owner_name == name) return i;
    return -1;
}

// turns a wallet address back into the owner's name
string nameOf(string address) {
    for (int i = 0; i < 3; i++)
        if (wallets[i].address == address) return wallets[i].owner_name;
    return "Unknown";
}

int main() {
    wallets[0] = create_wallet("Raheel", 41000, 51000);
    wallets[1] = create_wallet("Nouman", 42000, 52000);
    wallets[2] = create_wallet("Manal", 43000, 53000);

    int choice = -1;
    transactions waiting[100];
    int count = 0;
    int nextId = 1;
    string rejected[100];
    int rejectedCount = 0;

    while (choice != 0) {
        cout << "\n1. Send money";
        cout << "\n2. Show waiting payments";
        cout << "\n3. Show rejected payments";
        cout << "\n0. Exit";
        cout << "\nEnter choice: ";
        choice = readNumber();

        if (choice == 1) {
            string from, to;
            int amount, fee;

            cout << "Your name: ";
            getline(cin >> ws, from);
            cout << "Send to: ";
            getline(cin >> ws, to);
            while (from.back() == ' ') from.pop_back();   // remove spaces at the end
            while (to.back() == ' ') to.pop_back();
            cout << "Amount: ";
            amount = readNumber();
            cout << "Fee: ";
            fee = readNumber();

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
            else if (count == 100)
                reason = "Waiting list is full";

            if (reason == "") {
                int i = count;
                // keep highest fee at the top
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
            }
            else {
                cout << "Rejected: " << reason << endl;
                if (rejectedCount < 100)
                    rejected[rejectedCount++] = reason;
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
        else if (choice != 0)
            cout << "Wrong choice\n";
    }
    return 0;
}