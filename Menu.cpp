#include <iostream>
#include <string>
using namespace std;

struct transactions {
    string sender;
    string receiver;
    int amount;
    int fee;
};

int readNumber() {
    int x;
    while (!(cin >> x)) {          // fails if letters are typed
        cin.clear();               // reset cin after the error
        cin.ignore(1000, '\n');    // throw away the bad input
        cout << "Please type a number: ";
    }
    cin.ignore(1000, '\n');        // throw away anything left on the line
    return x;
}
int main() {
    int choice = -1;

    transactions waiting[100];   // room for 100 payments
    int count = 0;               // how many are saved
    
    string rejected[100];    // reasons
    int rejectedCount = 0;

    while (choice != 0)
    {
        cout << "\n1. Send money";
        cout << "\n2. Show waiting payments";
        cout << "\n3. Show rejected payments";
        cout << "\n0. Exit";
        cout << "\nEnter choice: ";
        choice = readNumber();

        if (choice == 1)
        {
            string from, to;
            int amount, fee;

            cout << "Your name: ";
            getline(cin >> ws, from);
            cout << "Send to: ";
            getline(cin >> ws, to);
            cout << "Amount: ";
            amount = readNumber();
            cout << "Fee: ";
            fee = readNumber();

            string reason = "";
            if (from == to)
                reason = "You cannot send money to yourself";
            else if (amount <= 0)
                reason = "Amount must be more than 0";
            else if (fee < 0)
                reason = "Fee cannot be negative";
            else if (count == 100)
                reason = "Waiting list is full";

            if (reason == "") {
                int i = count;
                // move lower-fee payments down to make space
                while (i > 0 && waiting[i - 1].fee < fee) {
                    waiting[i] = waiting[i - 1];
                    i--;
                }
                waiting[i].sender = from;
                waiting[i].receiver = to;
                waiting[i].amount = amount;
                waiting[i].fee = fee;
                count++;
                cout << "Payment added to waiting list\n";
            }
            else {
                cout << "Rejected: " << reason << endl;
                if (rejectedCount < 100) {
                    rejected[rejectedCount] = reason;
                    rejectedCount++;
                }
            }
        }
        else if (choice == 2)
        {
            if (count == 0)
                cout << "No payments waiting\n";
            for (int i = 0; i < count; i++)
                cout << waiting[i].sender << " -> " << waiting[i].receiver
                << " : " << waiting[i].amount
                << " (fee " << waiting[i].fee << ")" << endl;
        }
        else if (choice == 3)
        {
            cout << "Total rejected: " << rejectedCount << endl;
            for (int i = 0; i < rejectedCount; i++)
                cout << i + 1 << ". " << rejected[i] << endl;
        }
        else if (choice != 0)
            cout << "Wrong choice\n";
    }
    return 0;
}