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
	int transaction_id;                 // Transaction number
	string sender;                     // Address of sender
	string receiver;                  // Address of receiver
	long long amount;                // Amount can be a huge one so we use this datatype
	long long fee;                  // The small payment that goes to the miner
	long long timestamp;	       // The time transaction was made: stored as a number
	unsigned long long signature; // Used when sender signs any transaction
};  

// Merkle root takes transaction hash as text so giving hash as text to the transaction 
string hash_transaction(transactions T)   // Making a general case so that it can be used by all transactions
{
	// We have used | to stop these attributes from merging with each other
	string text = to_string(T.transaction_id) + "|" + T.sender + "|" + T.receiver + "|" + to_string(T.amount)
		+ "|" + to_string(T.fee) + "|" + to_string(T.timestamp);  
	return compute_hash(text);     // Hash this text so we can detect any tampering  
}

// Making another hash for signing because this is maths part and it takes transaction hash as number
unsigned long long hash_transaction_number(transactions T, unsigned long long modulus)
{
	string text = to_string(T.transaction_id) + "|" + T.sender + "|" + T.receiver + "|" + to_string(T.amount)
		+ "|" + to_string(T.fee) + "|" + to_string(T.timestamp);
	return compute_seal(text, team_seed) % modulus;     // % modulus keeps the number smaller than modulus
}

// Creating a temporary block structure
struct block
{
	int index;                    // Block number
	long long timestamp;         // Time when block was made
	string previous_hash;       // Hash of the block before this one
	string merkle_root;        // One hash that represents all transactions in this block 
	long long nonce;          // A number the miner keeps changing (a guess) until the block hash starts with enough zeros 
	int difficulty;          // How many zeros hash must starts with like for Difficulty-2 : Two
	string team_name;       // Used for only genesis block so that when it changes then whole chain gets affected
	string members;        //  Used for only genesis block that stores all members full names
	string message;       //   Used for genesis block for our project theme or message
	transactions* tx_list = nullptr;     // The transaction inside this block 
	int transaction_count = 0;          // How many transactions
	string hash = "";                  // This block's own hash 
	block* next = nullptr;            // Pointer to the next block
};

// Giving hash to one block 
string hash_block(block B)
{
	string text;
	text = to_string(B.index) + "|" + to_string(B.timestamp) + "|" + B.previous_hash + "|" + B.merkle_root + "|"
		+ to_string(B.nonce) + "|" + to_string(B.difficulty);    // Converting any digits to string and then adding with | in between every attribute to differ them from each other
	// Now we create a hash for our genesis block which is at index 0
	if (B.index == 0)
	{
		text = text + "|" + B.team_name + "|" + B.members + "|" + B.message ;
	}
	
	return compute_hash(text);   // Hash the joined text and give the result back
}

// Creating a merkle root function
const int max_transactions = 100;  // Maximum transactions we handle in our one block 
// Give one merkle root from an array of transaction hashes 
string merkle_root(string hashes[], int count)
{
	if (count == 0)
	{
		return compute_hash(""); // No transactions:  So we make a hash of empty text 
	}
	string list[max_transactions + 1];  // Doing plus one to handle odd ones like for lets say 3 hashes we need to pair last one with itself
	// Copying hashes to lists so we perform our operations on lists rather on hashes so original array of hashes remain unchanged
	for (int i = 0; i < count; i++)
	{
		list[i] = hashes[i];
	}
	// Repeat until we get only one hash that is called merkle root
	while (count > 1)
	{
		// In case count is odd so last hash does not have any hash to pair with so we pair it with itself
		if (count % 2 != 0)
		{
			list[count] = list[count - 1];   // Lets say count is 3 so we make hash at index 3 to be hash at index 2 which is last one and in this way we pair last one with itself 
			count++;   // To make it even and like now there is one more hash so we increase count too to pair them 		
		}
		// Now for even count we will pair each with its neighbour like so first pair will go to 0 index and then second to 1 and so on
		for (int i = 0; i < count; i += 2)   // Increasing i by 2 because we are pairing 
		{
			list[i / 2] = compute_hash(list[i] + list[i + 1]);
			// Each pair has become one hash now so we are left with half hashes now 
			
		}
		
		count = count / 2;   // We have made two hashes as one now so we will make count half too in order to run our while loop again if count is > 1

	}
	// After our operations we are left with only one hash that is merkle root so we return it after loop
	return list[0];   // It will be at index 0
}
// Computing our mathematical part for wallets, keys & signatures
// First function of base^exponent % mod to lock or unlock number for signature
unsigned long long modular_power(unsigned long long base, unsigned long long exponent, unsigned long long modulus)
{
	unsigned long long result = 1;   // Initializing our result with 1 so to do our operations on it
	base = base % modulus;          // To wrap our number so we start with a small number
	while (exponent > 0)           // Repeat until our power is equal to 0
	{
		if (exponent % 2 == 1)   // In case the power is odd
		{
			result = (result * base) % modulus;   // Multiply our result with base and keeps only modulus of it and store it in our result variable
		}
		// Below two lines execute always whether if is true or false doesnt matter
		base = (base * base) % modulus;          // Square our base and keep only the remainder
		exponent = exponent / 2;                // Reduce the power to half 
	}
	return result;    // Basically it is (base ^ exponent) % modulus e.g (2^6) % 5 = 4
}
// In our second function we find a private key that matches our public key thats formula in simple words is (1+multiple*secret_total)/public_key
unsigned long long find_private_key(unsigned long long public_key, unsigned long long secret_total)
{
	// Multiples are 1,2,3,4.... & secret_total is made from two primes by the formula (first_prime_number - 1) * (second_prime_number - 1)
	for (unsigned long long multiple = 1; multiple < public_key; multiple++)
	{
		unsigned long long result = 1 + multiple * secret_total;  // Numerator of our formula
		if (result % public_key == 0)                  // Checks if public key divides result exactly because C++ drops the decimal part when dividing whole numbers (truncating), if yes then we move to find private key and if not then we go back to our loop
		{
			return result / public_key;               // Our private key is found if this executes
		}
	}
	return 0;     // If private key is not found
}
// Finding prime numbers to be used for our secret_total
bool is_prime(unsigned long long number)
{
	int count = 0;
	for (int i = 1; i <= number; i++)
	{
		if (number % i == 0)
		{
			count++;
		}
	}
	if (count == 2)    //  A prime only has two factors
	{
		return true;
	}
	else
	{
		return false;
	}
}
// Generating two prime numbers
unsigned long long generate_prime_numbers(unsigned long long number)
{
	while (!is_prime(number))
	{
		number++;
		
	}
	return number;    // We will use this to generate our 2 prime numbers 
}
// Creating wallet structure
struct wallet
{
	string owner_name;
	unsigned long long public_key;      // Used to verify signatures, everyone can see it
	unsigned long long private_key;    // Used to sign transactions, only owner can see it
	unsigned long long modulus;       // It is equal to first_prime * second_prime & is needed by both keys 
	string address;                  // 16 bit character hash made from public key & modulus
    long long balance;              // Amount of coins the wallet has, set it to long long to have negative values too which will be later discarded when verifying
};
// Now creating a wallet with its own keys
wallet create_wallet(string name, unsigned long long first_start, unsigned long long second_start)
{
	wallet wallet_creation;
	unsigned long long first_prime_number = generate_prime_numbers(first_start);
	unsigned long long second_prime_number = generate_prime_numbers(second_start);

	wallet_creation.owner_name = name;
	wallet_creation.modulus = first_prime_number * second_prime_number;
	unsigned long long secret_total = (first_prime_number - 1) * (second_prime_number - 1);  
	
	wallet_creation.public_key = 65537;  // Giving our public key a odd value so secret_total dont returns 0
	wallet_creation.private_key = find_private_key(wallet_creation.public_key, secret_total);  // We called our already defined function
	// The public key and modulus together identify the wallet
	wallet_creation.address = compute_hash(to_string(wallet_creation.public_key) + "|" + to_string(wallet_creation.modulus)); //Now calling our hash function to make a hash of our address
	wallet_creation.balance = 0;   // Initially our balance is zero
	return wallet_creation;
}
// Sender signs the transaction with a private key
unsigned long long sign_transaction(transactions T, wallet W)
{
	// For signing transaction we use wallet senders private key and modulus
	unsigned long long fingerprint = hash_transaction_number(T, W.modulus);  // Gives transactions as number that is our fingerprint
	return modular_power(fingerprint, W.private_key, W.modulus);  // Locking our transaction with private key so it is secured
}

// Now verifying any transaction by its signatures
bool verify_transaction(transactions T, unsigned long long public_key, unsigned long long modulus)
{
	unsigned long long fingerprint = hash_transaction_number(T, modulus);     // Making our fingerprint again to compare
	unsigned long long unlocking_fingerprint = modular_power(T.signature, public_key, modulus);   // Calling our modular function: (T.signature^public_key) % modulus
	if (fingerprint == unlocking_fingerprint)
	{
		return true;      // There is no tampering
	}
	else
	{
		return false;    // That means someone changed any transaction
	}
}


block createGenesisBlock()
{
	block genesis;

	genesis.index = 0;
	genesis.timestamp = 20261203000000LL;
	genesis.previous_hash = "0000000000000000";
	genesis.merkle_root = compute_hash("");
	genesis.nonce = 0;
	genesis.difficulty = 3;

	genesis.team_name = "KhairChain";

	genesis.members = "Muhammad Nouman Khan, Manal Mahfooz Raja, Raheel Khan";

	genesis.message = "Every act of giving, sealed forever.";

	// Find a nonce that satisfies difficulty 3
	string seal = hash_block(genesis);

	while (seal.substr(0, 3) != "000")
	{
		genesis.nonce++;
		seal = hash_block(genesis);
	}

	return genesis;
}

void displayGenesisBlock(block genesis)
{
	cout << "\n       KHAIRCHAIN GENESIS BLOCK       \n";

	cout << "Block Index: " << genesis.index << endl;
	cout << "Team Name: " << genesis.team_name << endl;
	cout << "Members: " << genesis.members << endl;
	cout << "Message: " << genesis.message << endl;

	cout << "Timestamp: 2026-12-03 00:00:00" << endl;
	cout << "Previous Hash: " << genesis.previous_hash << endl;
	cout << "Seed: " << team_seed << endl;
	cout << "Difficulty: " << genesis.difficulty
		<< " leading zeros" << endl;
	cout << "Nonce: " << genesis.nonce << endl;
	cout << "Block Seal: " << hash_block(genesis) << endl;
}

// Now chain verifier
// Case a: Is our computed hash correct
bool check_hash(block B)
{
	string new_hash = hash_block(B);   // Make the hash again from block values
	if (B.hash == new_hash)           // Compared it with the hash that we stored earlier in the block 
	{
		return true;                // They are same so block is not changed 
	}
	else
	{
		return false;            // Our previous hash and this one are different that means block was changed
	}
}

// Case b: An attacker might change one block thats why case a is not that safe so we add this in which we find out does this block point to block before it
bool check_link(block B, block earlier)     // B is block for which we are checking, previous is the block that is right before it
{
	if (B.previous_hash == earlier.hash)
	{
		return true;     // That means these two blocks are next to each other and previous is just before B block
	}
	return false;     // Link is broken that means either the previous block was changed or this B block was changed
}
// Case b: For genesis block since it is the first block and it does not have any previous block
bool check_genesis_link(block B)
{
	// Since by our defined rule: genesis block always keeps sixteen zeros as its previous hash
	if (B.previous_hash == "0000000000000000")
	{
		return true;    // That means B is a genesis block
	}
	return false;     // Someone changed the genesis blocks previous hash
}

// Case c: Checking whether minors work was accurate or not, a properly mined work has hash that starts with enough zeros (like in our case 3)
bool check_proof_of_work(block B, int required_zeros)
{
	if (B.difficulty < required_zeros)    // The blocks difficulty must not be easier then what our chain demands like it cant be < 3
	{
		return false;
	}
	 //  Now we will look at first letter of hash to look whether it starts with required zeros or not
	for (int i = 0; i < required_zeros; i++)
	{
		if (B.hash[i] != '0')    // If true means we found a starting character that was not zero like in our case we look for first 3 characters if any one of them is non zero we simply say false
		{
			return false;
		}
	}
	return true;    // All above conditions are false and our hash start with required zeros like in our case 3 so work is fine
}

// Case d: Checking whether our transactions inside a block still matches the merkle root we already computed for that block
bool check_merkle(block B)
{
	// An empty row of boxes so each box will hold hash of one transaction
	string hashes[max_transactions + 1];   
	for (int i = 0; i < B.transaction_count; i++)    // Running a loop for each transaction in this block
	{
		hashes[i] = hash_transaction(B.tx_list[i]); // Giving hash to each transaction
	}
	// Now making a fresh root to compute a single hash of these transactions 
	string fresh_root = merkle_root(hashes, B.transaction_count);
	// Comparing with the root of this block already saved 
	if (fresh_root == B.merkle_root)
	{
		return true;      // Same root means nobody changed any transaction
	}
	else
	{
		return false;    // Different root means someone changed any transaction
	}
}

// Helper function for case e. Finding which wallet owns an address, it gives position of that wallet or -1 if nobody owns it
int find_wallet_position(wallet wallets[], int wallet_count, string address)
{
	for (int w = 0; w < wallet_count; w++)         // Check wallets one by one
	{
		if (wallets[w].address == address)
		{
			return w;                             // Found it so we give its position
		}
	}
	return -1;                                   // Checked all wallets and found nothing
}

// Case e: Checking whether every transaction in a block was really signed by its sender
bool check_signatures(block B, wallet wallets[], int wallet_count)
{
	for (int i = 0; i < B.transaction_count; i++)        // Check each transaction in the block
	{
		transactions T = B.tx_list[i];                  // T is the transaction we are checking now

		if (i == 0 &&T.sender == "COINBASE")           // Reward has no wallet and no signature and it is the first transaction in block
		{
			continue;                                 // So skip it and go to the next one
		}

		int position = find_wallet_position(wallets, wallet_count, T.sender);   // Find the sender's wallet
		if (position == -1)
		{
			return false;                            // No wallet owns this address
		}

		// Check the signature with the sender's public key and modulus
		if (!verify_transaction(T, wallets[position].public_key, wallets[position].modulus))
		{
			return false;                          // Signature is not valid
		}
	}
	return true;                                  // All transactions passed
}

const int max_chain_transactions = 1000;   // Maximum transactions we can track in the whole chain

// Case f (part 1): Checking that no transaction id appears twice in the whole chain, because the same payment used twice is a double spend
// seen_ids keeps ids of all earlier transactions & seen_count tells how many are stored, & is used with it so that changes are saved outside the function too
bool check_double_spend(block B, int seen_ids[], int& seen_count)
{
	for (int i = 0; i < B.transaction_count; i++)        // Check each transaction in the block
	{
		if (i == 0 && B.tx_list[i].sender == "COINBASE")    // Reward always has id 0, so we do not count it
		{
			continue;                                      // Skip it and go to the next transaction
		}
		int id = B.tx_list[i].transaction_id;           // Id of the transaction we are checking now

		for (int j = 0; j < seen_count; j++)           // Compare it with every id we saw before
		{
			if (seen_ids[j] == id)
			{
				return false;                         // Same id came again so it is a double spend
			}
		}

		if (seen_count == max_chain_transactions)    // No room left in our list to store more ids
		{
			return false;
		}
		seen_ids[seen_count] = id;                  // New id so we store it for the next checks
		seen_count++;
	}
	return true;                                   // All ids were new
}

// Case f (part 2): Checking that no wallet balance goes below zero, we replay all payments from the start and keep a running balance for each wallet
// balances[] is a separate list with same positions as wallets[] and every balance starts from zero because coins only come from rewards
bool check_balances(block B, wallet wallets[], int wallet_count, long long balances[])
{
	for (int i = 0; i < B.transaction_count; i++)         // Check each transaction in the block
	{
		transactions T = B.tx_list[i];                   // T is the transaction we are checking now

		if (T.amount <= 0 || T.fee < 0)                 // A zero or negative amount or fee would let someone steal coins
		{
			return false;
		}

		int receiver_position = find_wallet_position(wallets, wallet_count, T.receiver);   // Find the receiver's wallet
		if (receiver_position == -1)
		{
			return false;                              // No wallet owns this address
		}

		if (i == 0 && T.sender == "COINBASE")         // Reward comes from nobody so only the receiver gets coins
		{
			balances[receiver_position] += T.amount;
		}
		else
		{
			int sender_position = find_wallet_position(wallets, wallet_count, T.sender);   // Find the sender's wallet
			if (sender_position == -1)
			{
				return false;                        // No wallet owns this address
			}

			balances[sender_position] -= (T.amount + T.fee);    // Sender pays the amount and the fee
			balances[receiver_position] += T.amount;           // Receiver gets the amount

			if (balances[sender_position] < 0)                // Sender spent more than he had
			{
				return false;
			}
		}
	}
	return true;                                            // Nobody went below zero
}

// Tamper Demo: Walks the whole chain from the genesis block and stops at the first problem
// first is the pointer to the genesis block, message gets the block number and the exact reason
bool verify_chain(block* first, int required_zeros, wallet wallets[], int wallet_count, string& message)
{
	if (first == nullptr)                       // Nothing to check
	{
		message = "Chain is empty";
		return false;
	}
	block* previous = nullptr;                 // The block just before the one we are checking
	int position = 0;                         // Block number: 0 is genesis, then 1, 2 ...

	long long balances[10] = { 0 };        // Running balance of each wallet (up to 10), all start from zero
	int seen_ids[max_chain_transactions];  // Ids of all transactions we have already checked
	int seen_count = 0;                    // How many ids are stored so far

	for (block* current = first; current != nullptr; current = current->next)   // Walk with pointers
	{
		// Case a: is the stored hash correct
		if (!check_hash(*current))
		{
			message = "Block " + to_string(position) + ": hash is wrong, the block data was changed";
			return false;
		}
		// Case b: does this block point to the block before it
		if (previous == nullptr)             // Genesis has no block before it
		{
			if (!check_genesis_link(*current))
			{
				message = "Block " + to_string(position) + ": genesis previous hash was changed";
				return false;
			}
		}
		else
		{
			if (!check_link(*current, *previous))
			{
				message = "Block " + to_string(position) + ": link is broken, previous hash does not match block " + to_string(position - 1);
				return false;
			}
		}
		previous = current;                 // Move one step forward
		// Case c: did the miner really do the work, the hash must start with enough zeros
		if (!check_proof_of_work(*current, required_zeros))
		{
			message = "Block " + to_string(position) + ": proof of work is not valid, hash does not start with " + to_string(required_zeros) + " zeros";
			return false;
		}
		// Case d: do the transactions still match the merkle root
		if (!check_merkle(*current))
		{
			message = "Block " + to_string(position) + ": merkle root does not match, a transaction was changed";
			return false;
		}
		// Case e: was every transaction really signed by its sender
		if (!check_signatures(*current, wallets, wallet_count))
		{
			message = "Block " + to_string(position) + ": a signature is not valid";
			return false;
		}
		// Case f: is any payment used twice (double spend)
		if (!check_double_spend(*current, seen_ids, seen_count))
		{
			message = "Block " + to_string(position) + ": double spend, a transaction id is repeated";
			return false;
		}
		// Case f: does any wallet go below zero when we replay the payments
		if (!check_balances(*current, wallets, wallet_count, balances))
		{
			message = "Block " + to_string(position) + ": balance check failed (negative balance, bad amount or unknown wallet)";
			return false;
		}
		position++;
	}
	message = "Chain is valid";
	return true;
}

// Runs the verifier and prints what it found after a change
void show_result(block* first, int required_zeros, wallet wallets[], int wallet_count, string change)
{
	string message;
	verify_chain(first, required_zeros, wallets, wallet_count, message);
	cout << change << " -> " << message << endl;
}

// Tamper demo: change one value, show that the verifier catches it, then put the value back
void tamper_demo(block* first, int required_zeros, wallet wallets[], int wallet_count)
{
	// Find a block that has a payment (position 0 is the reward, so we need at least 2)
	block* b = first;
	while (b != nullptr && b->transaction_count < 2)
	{
		b = b->next;
	}
	if (b == nullptr)
	{
		cout << "Send a payment and mine a block first" << endl;
		return;
	}

	// 1. Amount
	b->tx_list[1].amount++;
	show_result(first, required_zeros, wallets, wallet_count, "Amount changed");
	b->tx_list[1].amount--;

	// 2. Signature
	b->tx_list[1].signature++;
	show_result(first, required_zeros, wallets, wallet_count, "Signature changed");
	b->tx_list[1].signature--;

	// 3. Nonce
	b->nonce++;
	show_result(first, required_zeros, wallets, wallet_count, "Nonce changed");
	b->nonce--;

	// 4. Previous hash (we keep a copy so we can put it back)
	string old_previous = b->previous_hash;
	b->previous_hash = "1111111111111111";
	show_result(first, required_zeros, wallets, wallet_count, "Previous hash changed");
	b->previous_hash = old_previous;

	// 5. Merkle root
	string old_root = b->merkle_root;
	b->merkle_root = "1111111111111111";
	show_result(first, required_zeros, wallets, wallet_count, "Merkle root changed");
	b->merkle_root = old_root;

	// Everything is back, so the chain must be valid again
	show_result(first, required_zeros, wallets, wallet_count, "Restored");
}

void mine(block& b, string previous)
{
	string hashes[max_transactions + 1];
	for (int i = 0; i < b.transaction_count; i++)
		hashes[i] = hash_transaction(b.tx_list[i]);
	b.previous_hash = previous;
	b.merkle_root = merkle_root(hashes, b.transaction_count);
	b.nonce = 0;
	b.difficulty = 3;
	b.hash = hash_block(b);
	while (!check_proof_of_work(b, 3))
	{
		b.nonce++;
		b.hash = hash_block(b);
	}
}

void test_verifier()
{
	wallet w[2] = { create_wallet("Ali", 40000, 50000), create_wallet("Sara", 41000, 51000) };
	transactions first[1] = { { 0, "COINBASE", w[0].address, 50, 0, 1000, 0 } };
	transactions second[2] = { { 0, "COINBASE", w[1].address, 52, 0, 2000, 0 },
							   { 1, w[0].address, w[1].address, 20, 2, 2001, 0 } };
	second[1].signature = sign_transaction(second[1], w[0]);

	block g = createGenesisBlock();
	g.hash = hash_block(g);
	block b1, b2;
	b1.index = 1; b1.timestamp = 1000; b1.tx_list = first;  b1.transaction_count = 1;
	b2.index = 2; b2.timestamp = 2000; b2.tx_list = second; b2.transaction_count = 2;
	mine(b1, g.hash);
	mine(b2, b1.hash);
	g.next = &b1;
	b1.next = &b2;

	string message;
	verify_chain(&g, 3, w, 2, message);
	cout << "Untouched: " << message << endl;

	second[1].signature++;              // change only the signature
	verify_chain(&g, 3, w, 2, message);
	cout << "Signature changed: " << message << endl;

	second[1].amount = 100;             // Ali has only 50
	second[1].signature = sign_transaction(second[1], w[0]);
	mine(b2, b1.hash);
	verify_chain(&g, 3, w, 2, message);
	cout << "Overspend: " << message << endl;
}

#ifndef NO_MAIN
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
	cout << "\nAfter just a one increment in amount: " << hash_transaction(T1) << endl;  // Our hash looks completely different: Tampering caught
	
	// Creating a Block B1 for testing
	block B1;
	// Another way of assigning values to structure objects
	B1.index = 1;
	B1.timestamp = 1200;
	B1.previous_hash = "0000a1b2c3d4e5f6";   
	B1.merkle_root = "ea90a20b9790d98c";
	B1.nonce = 0;     
	B1.difficulty = 2;
	// Testing our sample output
	cout << "Block hash, nonce 0: " << hash_block(B1) << endl;
	B1.nonce = 1;         // Miner tries next nonce
	cout << "Block hash, nonce 1: " << hash_block(B1) << endl;
	   
	// Testing merkle root by creating some transactions
	transactions A;   
	A.transaction_id = 1;
	A.sender = "Ronaldo";
	A.receiver = "Messi";
	A.amount = 5000;
	A.fee = 10;
	A.timestamp = 1000;

	transactions B;
	B.transaction_id = 2;
	B.sender = "Starc";
	B.receiver = "Cummins";
	B.amount = 6000;
	B.fee = 20;
	B.timestamp = 1001;

	transactions C;
	C.transaction_id = 3;
	C.sender = "Alan Walker";
	C.receiver = "Bryce Savage";
	C.amount = 8000;
	C.fee = 50;
	C.timestamp = 1002;

	// Making these into an array to store their hashes
	string hashes[3] = { hash_transaction(A), hash_transaction(B), hash_transaction(C) };
	// No transaction at count = 0 so root is hash of empty text
	cout << "\nMerkle root of 0 transactions: " << merkle_root(hashes, 0) << endl;   
	// At count 1 there is A transaction so root is equal to the hash of A transaction
	cout << "\nMerkle root of 1 transactions: " << merkle_root(hashes, 1) << endl;   
	/* At count 2 there are 2 transactions A & B which is even so they pair with one and we compute
	its merkle root by adding their hashes and then computing root */
	cout << "\nMerkle root of 2 transactions: " << merkle_root(hashes, 2) << endl; 
	// At count 3 there are 3 transactions A,B & C so count is odd so we pair C with itself and got 2 pairs then we make them as single pair and compute merkle root 
	cout << "\nMerkle root of 3 transactions: " << merkle_root(hashes, 3) << endl; 

	C.amount = 10000;  // Someone changed amount of 3rd transaction
	hashes[2] = hash_transaction(C);   // C hash changes so its merkle root also changes
	cout << "\nMerkle root of 3 transactions after change: " << merkle_root(hashes, 3) << endl;
	
	// Testing our genesis block
	block test_genesis = createGenesisBlock();      // Making a block for our testing purpose 
	displayGenesisBlock(test_genesis);             // Using our defined function to print it
	test_genesis.message = "Every act of giving, sealed forever!";   // Changing just last character
	displayGenesisBlock(test_genesis);           // Using our defined function to print updated message too and it will change our our genesis block which will then affect whole chain 
	
	// Testing our prime numbers generation
	unsigned long long first_prime = generate_prime_numbers(40000);       // Generating a larger starting value to make our signatures stronger
	unsigned long long second_prime = generate_prime_numbers(50000);
	cout << "\nFirst prime: " << first_prime << endl;
	cout << "Second prime: " << second_prime << endl;

	// Testing our wallet function
	wallet first_wallet;
	first_wallet = create_wallet("Nouman", 40000, 50000);
	cout << "\nOwner: " << first_wallet.owner_name << endl;
	cout << "Public key: " << first_wallet.public_key << endl;
	cout << "Private key: " << first_wallet.private_key << endl;
	cout << "Modulus: " << first_wallet.modulus << endl;
	cout << "Address: " << first_wallet.address << endl;
	cout << "Balance: " << first_wallet.balance << endl;

	// Testing our signatures
	transactions signed_transaction;
	signed_transaction.transaction_id = 1;
	signed_transaction.amount = 5000;
	signed_transaction.timestamp = 1000;
	signed_transaction.fee = 10;
	signed_transaction.sender = first_wallet.address;
	signed_transaction.receiver = "receiver_address";
	signed_transaction.signature = 0;            // Empty until the owner signs it

	// Making a signature for it
	signed_transaction.signature = sign_transaction(signed_transaction, first_wallet);  // Owner signs it
	cout << "\nSignature valid: " << verify_transaction(signed_transaction, first_wallet.public_key, first_wallet.modulus) << endl;
	// Changing transaction amount to see if our tempering works or not
	signed_transaction.amount = 5001;   //  Just added one to the amount 
	cout << "After changing amount: " << verify_transaction(signed_transaction, first_wallet.public_key, first_wallet.modulus) << endl;

	// Testing our chain verifier: case a
	block g = createGenesisBlock();
	g.hash = hash_block(g);
	cout << "Hash made again: " << hash_block(g) << endl;
	cout << "Check (a) untouched: " << check_hash(g) << endl;

	g.message = "Every act of giving, sealed forever!";        // We just added ! to detect tampering
	cout << "\nStored hash: " << g.hash << endl;
	cout << "Hash made again: " << hash_block(g) << endl;
	cout << "Check (a) after change: " << check_hash(g) << endl;

	// Testing our chain verifier: case b
  
	block genesis = createGenesisBlock();
	genesis.hash = hash_block(genesis);

	// make block 1 and write genesis hash inside it as its note
	block block1;
	block1.index = 1;
	block1.timestamp = 1200;
	block1.previous_hash = genesis.hash;
	block1.merkle_root = compute_hash("");
	block1.nonce = 0;
	block1.difficulty = 3;
	block1.hash = hash_block(block1);

	// check whether everything is fine
	cout << "Genesis hash: " << genesis.hash << endl;
	cout << "Block 1 note: " << block1.previous_hash << endl;
	cout << "Genesis check: " << check_genesis_link(genesis) << endl;
	cout << "Block 1 check: " << check_link(block1, genesis) << endl;

	// attacker changes genesis and fixes genesis own hash
	genesis.nonce++;
	genesis.hash = hash_block(genesis);

	// check again
	cout << "\nAfter attack" << endl;
	cout << "Genesis hash: " << genesis.hash << endl;
	cout << "Block 1 note: " << block1.previous_hash << endl;
	cout << "Check (a) on genesis: " << check_hash(genesis) << endl;
	cout << "Block 1 check: " << check_link(block1, genesis) << endl;
	
	// Testing our chain verifier: case c
	block c = createGenesisBlock();
	c.hash = hash_block(c);
	cout << "Genesis hash: " << c.hash << endl;
	cout << "Untouched, check (c): " << check_proof_of_work(c, 3) << endl;

	c.nonce++;
	c.hash = hash_block(c);
	cout << "\nNonce changed, new hash: " << c.hash << endl;
	cout << "Check (a): " << check_hash(c) << endl;
	cout << "Check (c): " << check_proof_of_work(c, 3) << endl;
	
	// Testing our chain verifier: case d
	transactions list[2] = { A, B };
	block d;
	d.tx_list = list;
	d.transaction_count = 2;
	string d_hashes[2] = { hash_transaction(A), hash_transaction(B) };
	d.merkle_root = merkle_root(d_hashes, 2);

	cout << "Saved merkle root: " << d.merkle_root << endl;
	cout << "Untouched, check (d): " << check_merkle(d) << endl;

	list[1].amount = 9999;      // Someone changes a transaction inside the block
	cout << "\nAmount changed, check (d): " << check_merkle(d) << endl;
	
	// Testing our chain verifier: case e
	wallet e_wallets[2];
	e_wallets[0] = create_wallet("Ali", 40000, 50000);
	e_wallets[1] = create_wallet("Sara", 41000, 51000);

	transactions e_list[2];
	// First one is the reward, it comes from COINBASE and has no signature
	e_list[0] = { 0, "COINBASE", e_wallets[0].address, 50, 0, 2000, 0 };
	// Second one: Ali sends 20 to Sara, then Ali signs it
	e_list[1] = { 1, e_wallets[0].address, e_wallets[1].address, 20, 2, 2001, 0 };
	e_list[1].signature = sign_transaction(e_list[1], e_wallets[0]);

	block e_block;
	e_block.tx_list = e_list;
	e_block.transaction_count = 2;

	cout << "Signature: " << e_list[1].signature << endl;
	cout << "Untouched, check (e): " << check_signatures(e_block, e_wallets, 2) << endl;

	e_list[1].amount = 2000;          // Someone changes the amount
	cout << "\nAmount changed, check (e): " << check_signatures(e_block, e_wallets, 2) << endl;
	e_list[1].amount = 20;           // Put it back

	e_list[1].sender = "unknown_address";     // Sender that no wallet owns
	cout << "Unknown sender, check (e): " << check_signatures(e_block, e_wallets, 2) << endl;

	// Testing our chain verifier: case f
	wallet f_wallets[2];
	f_wallets[0] = create_wallet("Ali", 40000, 50000);
	f_wallets[1] = create_wallet("Sara", 41000, 51000);
	long long f_balances[2] = { 0, 0 };         // Every wallet starts from zero when we replay the chain

	transactions f_list[2];
	f_list[0] = { 0, "COINBASE", f_wallets[0].address, 50, 0, 2000, 0 };               // Ali gets 50 as reward
	f_list[1] = { 1, f_wallets[0].address, f_wallets[1].address, 20, 2, 2001, 0 };    // Ali sends 20 to Sara with fee 2

	block f_block;
	f_block.tx_list = f_list;
	f_block.transaction_count = 2;

	cout << "Untouched, check (f): " << check_balances(f_block, f_wallets, 2, f_balances) << endl;
	cout << "Ali balance: " << f_balances[0] << endl;
	cout << "Sara balance: " << f_balances[1] << endl;

	f_balances[0] = 0;       // Start again from zero
	f_balances[1] = 0;
	f_list[1].amount = 100;       // Someone changes the amount so Ali sends more than he has
	cout << "\nAmount changed, check (f): " << check_balances(f_block, f_wallets, 2, f_balances) << endl;
	cout << "Ali balance: " << f_balances[0] << endl;
	f_list[1].amount = 20;        // Put it back

	int seen_ids[max_chain_transactions];
	int seen_count = 0;
	cout << "\nFirst time, double spend check (f): " << check_double_spend(f_block, seen_ids, seen_count) << endl;
	cout << "Same block again, double spend check (f): " << check_double_spend(f_block, seen_ids, seen_count) << endl;

	// Testing double spend with two blocks that each have a reward
	transactions r1[1] = { { 0, "COINBASE", "x", 50, 0, 1, 0 } };
	transactions r2[1] = { { 0, "COINBASE", "x", 50, 0, 2, 0 } };
	block k1; k1.tx_list = r1; k1.transaction_count = 1;
	block k2; k2.tx_list = r2; k2.transaction_count = 1;
	int ids[max_chain_transactions]; int idc = 0;
	cout << "\nBlock 1 double spend check: " << check_double_spend(k1, ids, idc) << endl;
	cout << "Block 2 double spend check: " << check_double_spend(k2, ids, idc) << endl;

	// Testing verify_chain: a and b
	block v0 = createGenesisBlock();
	v0.hash = hash_block(v0);
	block v1;
	v1.index = 1; v1.timestamp = 1200; v1.previous_hash = v0.hash; v1.merkle_root = compute_hash(""); v1.nonce = 0; v1.difficulty = 3;
	v1.hash = hash_block(v1);
	block v2;
	v2.index = 2; v2.timestamp = 1300; v2.previous_hash = v1.hash; v2.merkle_root = compute_hash(""); v2.nonce = 0; v2.difficulty = 3;
	v2.hash = hash_block(v2);
	v0.next = &v1;      // Link the three blocks with pointers
	v1.next = &v2;
	wallet v_wallets[1];
	string vmessage = "";

	cout << "\nUntouched: " << verify_chain(&v0, 3, v_wallets, 0, vmessage) << " | " << vmessage << endl;

	v1.nonce = 5;       // Attacker changes block 1 only
	cout << "Block 1 changed: " << verify_chain(&v0, 3, v_wallets, 0, vmessage) << " | " << vmessage << endl;

	v1.hash = hash_block(v1);      // Attacker also fixes block 1 own hash
	cout << "Block 1 changed and hash fixed: " << verify_chain(&v0, 3, v_wallets, 0, vmessage) << " | " << vmessage << endl;

	// Testing verify_chain: c and d
	block m0 = createGenesisBlock();
	m0.hash = hash_block(m0);

	transactions m_list[2] = { A, B };
	string m_hashes[2] = { hash_transaction(A), hash_transaction(B) };

	block m1;
	m1.index = 1; m1.timestamp = 1200; m1.previous_hash = m0.hash;
	m1.tx_list = m_list; m1.transaction_count = 2;
	m1.merkle_root = merkle_root(m_hashes, 2);
	m1.nonce = 0; m1.difficulty = 3;
	m1.hash = hash_block(m1);
	while (!check_proof_of_work(m1, 3))      // Mining: try nonces until the hash starts with 000
	{
		m1.nonce++;
		m1.hash = hash_block(m1);
	}
	m0.next = &m1;
	string mmessage = "";

	cout << "\nUntouched: " << verify_chain(&m0, 3, v_wallets, 0, mmessage) << " | " << mmessage << endl;

	m_list[1].amount = 9999;      // Someone changes a transaction inside block 1
	cout << "Amount changed: " << verify_chain(&m0, 3, v_wallets, 0, mmessage) << " | " << mmessage << endl;
	m_list[1].amount = 6000;      // Put it back

	m1.nonce++;                   // Someone changes the nonce and fixes the hash
	m1.hash = hash_block(m1);
	cout << "Nonce changed and hash fixed: " << verify_chain(&m0, 3, v_wallets, 0, mmessage) << " | " << mmessage << endl;

	test_verifier();

	cout << "\n\n";
	return 0;
}
#endif	