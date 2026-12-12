#include <iostream>
#include <string>
using namespace std;

struct transactions {
    string sender;
    string receiver;
    int amount;
    int fee;
};

int main() {
    int choice = -1;

    transactions waiting[100];   // room for 100 payments
    int count = 0;               // how many are saved

    while (choice != 0) {
        cout << "\n1. Send money";
        cout << "\n2. Show waiting payments";
        cout << "\n0. Exit";
        cout << "\nEnter choice: ";
        cin >> choice;

        if (choice == 1)
        {
            string from, to;
            int amount, fee;

            cout << "Your name: ";
            getline(cin >> ws, from);
            cout << "Send to: ";
            getline(cin >> ws, to);
            cout << "Amount: ";
            cin >> amount;
            cout << "Fee: ";
            cin >> fee;

            if (from == to)
                cout << "You cannot send money to yourself\n";
            else if (amount <= 0)
                cout << "Amount must be more than 0\n";
            else if (fee < 0)
                cout << "Fee cannot be negative\n";
            else
            {
                if (count == 100)
                    cout << "Waiting list is full\n";
                else {
                    waiting[count].sender = from;
                    waiting[count].receiver = to;
                    waiting[count].amount = amount;
                    waiting[count].fee = fee;
                    count++;
                    cout << "Payment added to waiting list\n";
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
        else if (choice != 0)
            cout << "Wrong choice\n";
    }
    return 0;
}