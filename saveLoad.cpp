// Save and load
#include <fstream>
#include <string>
using namespace std;

// Writes one transaction (7 lines)
void saveTransaction(ofstream& file, transactions T)
{
	file << T.transaction_id << endl;
	file << T.sender << endl;
	file << T.receiver << endl;
	file << T.amount << endl;
	file << T.fee << endl;
	file << T.timestamp << endl;
	file << T.signature << endl;
}

// Saves wallets, blocks and waiting payments
bool saveData(string filename, blockchain& chain, wallet wallets[], int wallet_count,
	transactions waiting[], int count)
{
	ofstream file(filename);
	if (!file)
		return false;    // File could not be opened

	// Wallets (balance is not saved, we calculate it again from the chain)
	for (int i = 0; i < wallet_count; i++)
	{
		file << wallets[i].owner_name << endl;
		file << wallets[i].public_key << endl;
		file << wallets[i].private_key << endl;
		file << wallets[i].modulus << endl;
		file << wallets[i].address << endl;
	}

	// Blocks, from genesis to the latest
	file << chain.chain_length << endl;
	for (block* b = chain.genesis_block; b != nullptr; b = b->next)
	{
		file << b->index << endl;
		file << b->timestamp << endl;
		file << b->previous_hash << endl;
		file << b->merkle_root << endl;
		file << b->nonce << endl;
		file << b->difficulty << endl;
		file << b->hash << endl;
		if (b == chain.genesis_block)    // Only genesis has these three
		{
			file << b->team_name << endl;
			file << b->members << endl;
			file << b->message << endl;
		}
		file << b->transaction_count << endl;
		for (int i = 0; i < b->transaction_count; i++)
			saveTransaction(file, b->tx_list[i]);
	}

	// Waiting payments (mempool)
	file << count << endl;
	for (int i = 0; i < count; i++)
		saveTransaction(file, waiting[i]);

	file << "END" << endl;
	file.close();
	return true;
}

// Reads one line of text. ok becomes false if the file has ended
string readText(ifstream& file, bool& ok)
{
	string line;
	if (!getline(file, line))
		ok = false;
	return line;
}

// Reads a line that must contain only a number
long long readValue(ifstream& file, bool& ok)
{
	long long number = 0;
	string rest;
	file >> number;          // Same as cin >> number, but from the file
	getline(file, rest);     // Whatever is left on that line
	if (!file || rest != "")    // No number, or something written after it
		ok = false;
	return number;
}

// Same, for keys and signatures which are unsigned
unsigned long long readBigValue(ifstream& file, bool& ok)
{
	unsigned long long number = 0;
	string rest;
	file >> number;
	getline(file, rest);
	if (!file || rest != "")
		ok = false;
	return number;
}

transactions loadTransaction(ifstream& file, bool& ok)
{
	transactions T;
	T.transaction_id = readValue(file, ok);
	T.sender = readText(file, ok);
	T.receiver = readText(file, ok);
	T.amount = readValue(file, ok);
	T.fee = readValue(file, ok);
	T.timestamp = readValue(file, ok);
	T.signature = readBigValue(file, ok);
	return T;
}

// Hashes are read exactly as saved (not recalculated), so tampering stays visible.
bool loadData(string filename, blockchain& chain, wallet wallets[], int wallet_count,
	transactions waiting[], int& count)
{
	ifstream file(filename);
	if (!file)
	{
        // Loads everything. If the file is damaged, the current data is NOT changed.
		cout << "Could not open " << filename << endl;
		return false;
	}
	bool ok = true;

	// We first load into temporary variables
	wallet temp_wallets[3];
	transactions temp_waiting[100];
	int temp_count = 0;
	blockchain temp;
	initChain(temp, chain.current_difficulty, chain.mining_reward);

	// Wallets
	for (int i = 0; i < wallet_count; i++)
	{
		temp_wallets[i].owner_name = readText(file, ok);
		temp_wallets[i].public_key = readBigValue(file, ok);
		temp_wallets[i].private_key = readBigValue(file, ok);
		temp_wallets[i].modulus = readBigValue(file, ok);
		temp_wallets[i].address = readText(file, ok);
		temp_wallets[i].balance = 0;
		if (temp_wallets[i].modulus == 0)    // We cannot divide by zero while verifying
			ok = false;
	}

	// Blocks
	long long length = readValue(file, ok);
	if (length < 1)
		ok = false;

	for (int n = 0; ok && n < length; n++)
	{
		block* b = new block;
		b->index = readValue(file, ok);
		b->timestamp = readValue(file, ok);
		b->previous_hash = readText(file, ok);
		b->merkle_root = readText(file, ok);
		b->nonce = readValue(file, ok);
		b->difficulty = readValue(file, ok);
		b->hash = readText(file, ok);
		if (n == 0)
		{
			b->team_name = readText(file, ok);
			b->members = readText(file, ok);
			b->message = readText(file, ok);
		}

		long long tx_count = readValue(file, ok);
		if (tx_count < 0 || tx_count > max_transactions)
			ok = false;
		if (ok && tx_count > 0)
		{
			b->transaction_count = tx_count;
			b->tx_list = new transactions[tx_count];
			for (int i = 0; i < tx_count; i++)
				b->tx_list[i] = loadTransaction(file, ok);
		}

		// Link the block at the end. We do not use appendBlock because it
		// refuses broken links, and the verifier should be the one to report them
		if (temp.genesis_block == nullptr)
			temp.genesis_block = b;
		else
			temp.latest_block->next = b;
		temp.latest_block = b;
		temp.chain_length++;

		if (!ok)
			cout << "Problem while reading block " << n << endl;
	}

	// Waiting payments
	if (ok)
	{
		temp_count = readValue(file, ok);
		if (temp_count < 0 || temp_count > 99)
			ok = false;
		for (int i = 0; ok && i < temp_count; i++)
			temp_waiting[i] = loadTransaction(file, ok);
		if (readText(file, ok) != "END")
			ok = false;
	}

	if (!ok)
	{
		cout << "The file is damaged or was edited wrongly. Nothing was loaded.\n";
		freeChain(temp);    // Free the half loaded blocks
		return false;
	}

	// Coins created so far, worked out again using the halving rules
	for (int n = 1; n < temp.chain_length; n++)
		temp.total_supply += rewardAfterCap(rewardForBlock(n), temp.total_supply);

	// Everything was read, so replace the old data
	freeChain(chain);
	chain = temp;
	for (int i = 0; i < wallet_count; i++)
		wallets[i] = temp_wallets[i];
	for (int i = 0; i < temp_count; i++)
		waiting[i] = temp_waiting[i];
	count = temp_count;
	return true;
}