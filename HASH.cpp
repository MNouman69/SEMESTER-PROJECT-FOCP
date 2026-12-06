#include<iostream>
#include<string>
using namespace std;
const int team_seed = 589719 + 593630 + 585476;

unsigned  long long compute_seal(string text, int team_seed)
{
	unsigned long long  seal = team_seed;
	for (int i = 0; i < text.length(); i++)
	{
		unsigned char ascii = text[i];   // To avoid negative value
		seal = (((seal ^ ascii) * 16777619) + 12345675);
		seal = seal ^ (seal >> 29);
	}
	seal = ((seal ^ 12345) * 1099511628211);
	seal = seal ^ (seal >> 32);
	seal = seal * (((0xabcdef234345ULL) * 589719 * 593630 * 585476) | 1ULL);   // To change leftmost bits too, ULL means unsigned long long which is used to avoid over flow
	seal = seal ^ (seal >> 33);
	return seal;
}

// Creating a function to convert our seal to hexadecimal values
string  to_hexadecimal(unsigned long long x)
{
	string digits = "0123456789abcdef";   // lookup table : the symbol at each position from 0 to 15
	string result = "";                  // Digits or Characters are stored here
	for (int i = 0; i < 16; i++)        // Loop for each hex digit (0-15)
	{
		result = digits[x % 16] + result;    // x % 16 = last digit as a number (0 to 15), digits[] will give number at any position from 0-15 (e.g 13 becomes 'd')


		x /= 16;      //Remove the digit we just stored
	}
	return result;      // Exactly 16 digits
}

// Gives the hash of any text as 16-character hex text so we combine our above two functions
string compute_hash(string text)
{
	return to_hexadecimal(compute_seal(text, team_seed));
}
  
// Creating a transaction structure
struct transactions
{
	int transaction_id;            // Transaction number
	string sender;                // Address of sender
	string receiver;             // Address of receiver
	long long amount;           // Amount can be a huge one so we use this datatype
	long long fee;             // The small payment that goes to the miner
	long long timestamp;	  // The time transaction was made: stored as a number
};  

// Giving hash to the transaction 
string hash_transaction(transactions T)   // Making a general case so that it can be used by all transactions
{
	// We have used | to stop these attributes from merging with each other
	string text = to_string(T.transaction_id) + "|" + T.sender + "|" + T.receiver + "|" + to_string(T.amount)
		+ "|" + to_string(T.fee) + "|" + to_string(T.timestamp);  
	return compute_hash(text);     // Hash this text so we can detect any tampering  
}
int main()
{
	cout << "Donate 500: " << compute_hash("Donate 500") << endl;
	cout << "Donate 501: " << compute_hash("Donate 501") << endl;
	cout << "donate 500: " << compute_hash("donate 500") << endl;

	// To use transaction structure
	transactions T1;
	T1 = { 1,"Donald Trump", "Joe Biden", 1500, 150, 140000000 };
	cout << T1.sender << " sends an amount of " << T1.amount << " to " << T1.receiver << endl;

	cout << "Original Hash: " << hash_transaction(T1);     // Hash of the original transaction
	T1.amount = 1501;                 // Someone changed our transaction amount
	cout << "\nAfter just a one increment in amount: " << hash_transaction(T1);  // Our hash looks completely different: Tampering caught
	cout << "\n\n";
	return 0;
}