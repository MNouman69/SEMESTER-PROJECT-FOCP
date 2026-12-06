#include<iostream>
#include<iomanip>
#include<string>
using namespace std;
const int team_seed = 589719 + 593630 + 585476;
unsigned  long long compute_seal(string text, int seed)
{
	unsigned long long  seal = seed;
	for (int i = 0; i < text.length(); i++)
	{
		unsigned char ascii = text[i];   // To avoid negative value
		seal = (((seal ^ ascii) * 16777619) + 12345675);
		seal = seal ^ (seal >> 29);
	}
	seal = ((seal ^ 12345) * 1099511628211);
	seal = seal ^ (seal >> 32);
	seal = seal * (((0xabcdef234345ULL) * 589719 * 593630 * 585476) | 1ULL);         // To change leftmost bits too, ULL means unsigned long long which is used to avoid over flow
	seal = seal ^ (seal >> 33 );
	return seal;
}

int main()
{
	 
	cout << hex << setfill('0');
	cout << "Donate 500: " << setw(16) << compute_seal("Donate 500", team_seed) << endl;
	cout << "Donate 501: " << setw(16) << compute_seal("Donate 501", team_seed) << endl;
	cout << "donate 500: " << setw(16) << compute_seal("donate 500", team_seed) << endl;



	return 0;
}