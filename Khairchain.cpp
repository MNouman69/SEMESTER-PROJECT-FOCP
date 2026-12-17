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
const int max_wallets = 10;   // Most wallets the program can hold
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


		bool is_reward = (i == 0 && T.sender == "COINBASE");     // Only the first transaction can be the reward

		if (T.fee < 0 || T.amount < 0 || (T.amount == 0 && !is_reward))    // Only the reward may be 0, a normal payment must be above 0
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

const long long initial_reward = 50;    // Block reward at the start
const int halving_interval = 10;       // The reward halves every 10 blocks
const long long max_supply = 1000;    // Total coins that can ever be created

// Reward for a block number before the cap is applied (block 0 is genesis: no reward)
long long rewardForBlock(int block_index)
{
	if (block_index < 1)
	{
		return 0;
	}
	int halvings = (block_index - 1) / halving_interval;   // How many times it has halved
	if (halvings > 62)
	{
		return 0;    // Shifting by 63 or more is not allowed, and the reward is 0 by then anyway
	}
	return initial_reward >> halvings;    // Shifting right by 1 divides by 2
}

// Lowers the reward if paying it in full would pass the supply cap
long long rewardAfterCap(long long reward, long long supply_so_far)
{
	long long coins_left = max_supply - supply_so_far;
	if (coins_left < 0)
	{
		coins_left = 0;
	}
	if (reward > coins_left)
	{
		return coins_left;
	}
	return reward;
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

#include<new>

// The whole chain: where it starts, where it ends, and its settings
struct blockchain
{
	block* genesis_block;        // Pointer to the first block
	block* latest_block;        // Pointer to the last block (so adding a block is quick)
	int chain_length;          // How many blocks are in the chain
	int current_difficulty;   // Zeros the hash needs right now
	long long mining_reward; // Coins given to the miner for each block
    long long total_supply;  // Coins created so far
};

// Puts the chain in an empty, valid state
void initChain(blockchain& chain, int difficulty, long long reward)
{
	chain.genesis_block = nullptr;
	chain.latest_block = nullptr;
	chain.chain_length = 0;
	chain.current_difficulty = difficulty;
	chain.mining_reward = reward;
	chain.total_supply = 0;
}

// Makes the genesis block on the heap and puts it first in the chain
block* addGenesisToChain(blockchain& chain)
{
	if (chain.genesis_block != nullptr)    // A chain can only have one genesis block
	{
		return nullptr;
	}
	block* g = new (nothrow) block(createGenesisBlock());   // Copy the finished genesis onto the heap
	if (g == nullptr)
	{
		return nullptr;
	}
	g->hash = hash_block(*g);    // Store its hash so block 1 can link to it
	g->next = nullptr;

	chain.genesis_block = g;
	chain.latest_block = g;
	chain.chain_length = 1;
	return g;
}

// Makes a new block on the heap
block* createBlock(int index, long long timestamp, string previous_hash, transactions txs[], int tx_count, int difficulty)
{
	// Reject bad input
	if (tx_count < 0 || tx_count > max_transactions || (tx_count > 0 && txs == nullptr))
	{
		return nullptr;
	}

	block* b = new (nothrow) block;
	if (b == nullptr)
	{
		return nullptr;
	}

	b->index = index;
	b->timestamp = timestamp;
	b->previous_hash = previous_hash;
	b->nonce = 0;
	b->difficulty = difficulty;
	b->transaction_count = tx_count;
	b->tx_list = nullptr;
	b->next = nullptr;

	// Copy the transactions into the block's own array
	string hashes[max_transactions + 1];
	if (tx_count > 0)
	{
		b->tx_list = new (nothrow) transactions[tx_count];
		if (b->tx_list == nullptr)      // Memory ran out: free what we already made so nothing leaks
		{
			delete b;
			return nullptr;
		}
		for (int i = 0; i < tx_count; i++)
		{
			b->tx_list[i] = txs[i];
			hashes[i] = hash_transaction(txs[i]);   // Hash of each transaction for the merkle root
		}
	}

	b->merkle_root = merkle_root(hashes, tx_count);
	b->hash = hash_block(*b);
	return b;
}

// Adds a block at the end of the chain.
bool appendBlock(blockchain& chain, block* new_block)
{
	if (new_block == nullptr || chain.latest_block == nullptr)
	{
		return false;    // Block missing or the genesis block has not been added yet
	}
	if (new_block->previous_hash != chain.latest_block->hash)
	{
		return false;    // This block does not link to the current last block
	}

	new_block->next = nullptr;
	chain.latest_block->next = new_block;    // Old last block now points to the new one
	chain.latest_block = new_block;         // New block becomes the last block
	chain.chain_length++;
	return true;
}

// Walks from the genesis block to the block at this position (0 = genesis). Gives nullptr if not found.
block* getBlockAt(blockchain& chain, int index)
{
	if (index < 0 || index >= chain.chain_length)
	{
		return nullptr;
	}
	block* current = chain.genesis_block;
	for (int i = 0; i < index && current != nullptr; i++)
	{
		current = current->next;
	}
	return current;
}

// Frees one block: first its transaction array, then the block itself
void freeBlock(block* b)
{
	if (b == nullptr)
	{
		return;
	}
	delete[] b->tx_list;
	b->tx_list = nullptr;
	delete b;
}

// We save the next pointer BEFORE deleting the current block
void freeChain(blockchain& chain)
{
	block* current = chain.genesis_block;
	while (current != nullptr)
	{
		block* saved_next = current->next;
		freeBlock(current);
		current = saved_next;
	}
	chain.genesis_block = nullptr;
	chain.latest_block = nullptr;
	chain.chain_length = 0;
}

// Prints every block by walking the chain with pointers (useful for testing)
void printChain(blockchain& chain)
{
	block* current = chain.genesis_block;
	while (current != nullptr)
	{
		cout << "Block " << current->index << " | txs: " << current->transaction_count
			<< " | prev: " << current->previous_hash
			<< " | hash: " << current->hash << endl;
		current = current->next;
	}
}

#include<ctime>

const string coinbase_sender = "COINBASE";   // Sender name of the reward transaction (it comes from no wallet)

// What the statistics part needs to know about one mining run
struct mining_result
{
	long long attempts;     // How many nonces were tried
	double seconds;        // Time taken to find the nonce
	long long total_fees; // Sum of the fees of the user transactions in the block
};

// True if the hash starts with at least 'difficulty' zeros
bool meetsDifficulty(string hash_text, int difficulty)
{
	for (int i = 0; i < difficulty; i++)
	{
		if (hash_text[i] != '0')
		{
			return false;
		}
	}
	return true;
}

// Makes the reward transaction that gives new coins to the miner
transactions createCoinbase(string miner_address, long long amount, long long timestamp)
{
	transactions cb = {};
	cb.transaction_id = 0;
	cb.sender = coinbase_sender;
	cb.receiver = miner_address;
	cb.amount = amount;
	cb.fee = 0;
	cb.timestamp = timestamp;
	return cb;
}

// Builds a block from the chosen transactions, mines it and adds it to the chain
bool mineBlock(blockchain& chain, string miner_address, transactions txs[], int tx_count, mining_result& result)
{
	// One slot of the block is kept for the coinbase
	if (tx_count < 0 || tx_count > max_transactions - 1 || (tx_count > 0 && txs == nullptr))
	{
		return false;
	}
	if (chain.latest_block == nullptr || miner_address == "")
	{
		return false;    // Genesis block missing or no miner given
	}
	if (chain.current_difficulty < 0 || chain.current_difficulty > 16)
	{
		return false;    // Our hash has 16 characters, so more zeros than that is impossible
	}

	long long timestamp = time(0);

	result.total_fees = 0;
	for (int i = 0; i < tx_count; i++)
	{
		result.total_fees += txs[i].fee;
	}

		// Reward for this block after halving and the supply cap
	   long long reward = rewardAfterCap(rewardForBlock(chain.chain_length), chain.total_supply);
	   chain.mining_reward = reward;

	   // Coinbase goes first. Miner gets the block reward plus all fees.
	  transactions block_txs[max_transactions];
	  block_txs[0] = createCoinbase(miner_address, reward + result.total_fees, timestamp);
	
	for (int i = 0; i < tx_count; i++)
	{
		block_txs[i + 1] = txs[i];
	}

	block* b = createBlock(chain.chain_length, timestamp, chain.latest_block->hash, block_txs, tx_count + 1, chain.current_difficulty);
	if (b == nullptr)
	{
		return false;
	}

	// Proof of work: change the nonce until the hash has enough leading zeros
	clock_t start = clock();
	while (!meetsDifficulty(b->hash, b->difficulty))
	{
		b->nonce++;
		b->hash = hash_block(*b);
	}
	result.seconds = double(clock() - start) / CLOCKS_PER_SEC;
	result.attempts = b->nonce + 1;    // nonce 0 was the first attempt

	if (!appendBlock(chain, b))
	{
		freeBlock(b);    // Should not happen, but do not leak the block
		return false;
	}

	chain.total_supply += reward;    // Only new coins count, fees already existed

	cout << "Block " << b->index << " mined" << endl;
	cout << "Nonce: " << b->nonce << " | Attempts: " << result.attempts << " | Time: " << result.seconds << " seconds" << endl;
	cout << "Hash: " << b->hash << endl;
	cout << "Coinbase: " << b->tx_list[0].amount << " coins to " << miner_address << endl;
	return true;
}

// Balance update: work out every wallet's balance from the blockchain
void updateBalances(blockchain& chain, wallet wallets[], int wallet_count)
{
	for (int w = 0; w < wallet_count; w++)
	{
		wallets[w].balance = 0;    // Start from zero so nothing is counted twice

		// Go through every block, from genesis to the latest
		for (block* b = chain.genesis_block; b != nullptr; b = b->next)
		{
			for (int i = 0; i < b->transaction_count; i++)
			{
				transactions T = b->tx_list[i];

				if (T.receiver == wallets[w].address)    // Money came in
					wallets[w].balance += T.amount;

				if (T.sender == wallets[w].address)      // Money went out, with the fee
					wallets[w].balance -= T.amount + T.fee;
			}
		}
	}
}

// Save and load
#include <fstream>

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
	file << wallet_count << endl;    // How many wallets, so load knows how many to read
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
bool loadData(string filename, blockchain& chain, wallet wallets[], int& wallet_count,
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
	wallet temp_wallets[max_wallets];
	int temp_wallet_count = 0;
	transactions temp_waiting[100];
	int temp_count = 0;
	blockchain temp;
	initChain(temp, chain.current_difficulty, chain.mining_reward);

	// Wallets
	temp_wallet_count = readValue(file, ok);
	if (temp_wallet_count < 1 || temp_wallet_count > max_wallets)
		ok = false;
	for (int i = 0; ok && i < temp_wallet_count; i++)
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
	wallet_count = temp_wallet_count;
	for (int i = 0; i < wallet_count; i++)
		wallets[i] = temp_wallets[i];
	for (int i = 0; i < temp_count; i++)
		waiting[i] = temp_waiting[i];
	count = temp_count;
	return true;
}


wallet wallets[max_wallets];
int walletCount = 5;    // Starts with three team wallets and two charities, more donor wallets can be created from the menu
const int first_charity = 3;    // Wallets at position 3 and 4 are charities, all other wallets are donors
const int charity_count = 2;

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
    for (int i = 0; i < walletCount; i++)
        if (wallets[i].owner_name == name) return i;
    return -1;
}

// True if the wallet at this position is a charity
bool isCharity(int position) {
    return position >= first_charity && position < first_charity + charity_count;
}

string nameOf(string address) {
    if (address == coinbase_sender)
        return "Reward";
    for (int i = 0; i < walletCount; i++)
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

// walk the chain and add up what a charity received from donors (the mining reward is not a donation)
long long getDonations(blockchain& chain, string address) {
    long long total = 0;
    for (block* b = chain.genesis_block; b != nullptr; b = b->next)
        for (int i = 0; i < b->transaction_count; i++) {
            transactions T = b->tx_list[i];
            if (T.receiver == address && T.sender != coinbase_sender) total += T.amount;
        }
    return total;
}

// Checks every waiting payment before mining: the signature must be valid and the sender must be able to pay
// Bad payments (for example edited by hand in the saved file) are removed so they never enter a block
int removeBadWaiting(blockchain& chain, transactions waiting[], int& count) {
    int removed = 0;
    long long spent[max_wallets] = {};     // What each wallet already promised in the payments checked so far
    int i = 0;
    while (i < count) {
        int s = find_wallet_position(wallets, walletCount, waiting[i].sender);
        int r = find_wallet_position(wallets, walletCount, waiting[i].receiver);
        bool good = (s != -1 && r != -1 && waiting[i].amount > 0 && waiting[i].fee >= 0);
        if (good)
            good = verify_transaction(waiting[i], wallets[s].public_key, wallets[s].modulus);
        if (good)
            good = (waiting[i].amount + waiting[i].fee + spent[s] <= getBalance(chain, wallets[s].address));
        if (good) {
            spent[s] += waiting[i].amount + waiting[i].fee;
            i++;
        }
        else {
            cout << "Removed payment #" << waiting[i].transaction_id << ": it was changed or the sender cannot pay\n";
            for (int j = i; j < count - 1; j++)    // Shift the rest one place to the left
                waiting[j] = waiting[j + 1];
            count--;
            removed++;
        }
    }
    return removed;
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

    long long donated = 0;
    int top = first_charity;
    for (int c = first_charity; c < first_charity + charity_count && c < walletCount; c++) {
        donated += getDonations(chain, wallets[c].address);
        if (getDonations(chain, wallets[c].address) > getDonations(chain, wallets[top].address))
            top = c;
    }
    cout << "Total donated: " << donated << endl;
    if (donated > 0)
        cout << "Most supported charity: " << wallets[top].owner_name << endl;

    int best = 0;
    for (int i = 1; i < walletCount; i++)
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
    wallets[3] = create_wallet("Edhi Foundation", 44000, 54000);
    wallets[4] = create_wallet("Shaukat Khanum", 45000, 55000);

	cout << "\n                 KhairChain                    \n";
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
        cout << "\n1. Donate to a charity";
        cout << "\n2. Show waiting payments";
        cout << "\n3. Show rejected payments";
        cout << "\n4. Mine a block";
        cout << "\n5. Show balances and blocks";
        cout << "\n6. Block details";
        cout << "\n7. Transaction history";
        cout << "\n8. Statistics";
        cout << "\n9. Payment status";
<<<<<<< HEAD
        cout << "\n10. Verify chain";
        cout << "\n11. Tamper demo";
        cout << "\n12. Save to file";
        cout << "\n13. Load from file";
        cout << "\n14. Create wallet";
        cout << "\n15. Donation report";
=======
		cout << "\n10. Verify chain";
		cout << "\n11. Tamper demo";
		cout << "\n12. Save to file";
		cout << "\n13. Load from file";
>>>>>>> e8b0bec1f7c6be16c8c7462b148342e41fbfdcbb
        cout << "\n0. Exit";
        cout << "\nEnter choice: ";
        choice = readNumber();

        if (choice == 1) {
            cout << "Charities: ";
            for (int c = first_charity; c < first_charity + charity_count && c < walletCount; c++)
                cout << wallets[c].owner_name << "   ";
            cout << endl;
            string from = readName("Your name: ");
            string to = readName("Charity name: ");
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
            else if (isCharity(s))
                reason = "A charity cannot donate";
            else if (!isCharity(r))
                reason = "You can only donate to a charity";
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
                cout << "Donation added to waiting list\n";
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
            removeBadWaiting(chain, waiting, count);    // Throw out waiting payments that were edited or cannot be paid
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
            for (int i = 0; i < walletCount; i++)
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
<<<<<<< HEAD
        else if (choice == 10) {
            string message;
            verify_chain(chain.genesis_block, chain.current_difficulty, wallets, walletCount, message);
            cout << message << endl;
        }
        else if (choice == 11)
            tamper_demo(chain.genesis_block, chain.current_difficulty, wallets, walletCount);
        else if (choice == 12) {
            if (saveData("khairchain.txt", chain, wallets, walletCount, waiting, count))
                cout << "Saved to khairchain.txt\n";
            else
                cout << "Could not save the file\n";
        }
        else if (choice == 13) {
            if (loadData("khairchain.txt", chain, wallets, walletCount, waiting, count)) {
                nextId = 1;   // continue after the biggest id already used
                for (block* b = chain.genesis_block; b != nullptr; b = b->next)
                    for (int i = 0; i < b->transaction_count; i++)
                        if (b->tx_list[i].transaction_id >= nextId)
                            nextId = b->tx_list[i].transaction_id + 1;
                for (int i = 0; i < count; i++)
                    if (waiting[i].transaction_id >= nextId)
                        nextId = waiting[i].transaction_id + 1;
                string message;
                verify_chain(chain.genesis_block, chain.current_difficulty, wallets, walletCount, message);
                cout << "Loaded. Verification: " << message << endl;
            }
        }
        else if (choice == 14) {
            if (walletCount == max_wallets)
                cout << "Wallet limit reached (" << max_wallets << ")\n";
            else {
                string name = readName("New wallet name: ");
                if (findWallet(name) != -1)
                    cout << "A wallet with this name already exists\n";
                else {
                    // Every new wallet starts from different numbers, so its keys are different
                    wallets[walletCount] = create_wallet(name, 41000 + walletCount * 1000, 51000 + walletCount * 1000);
                    walletCount++;
                    cout << "Wallet created for " << name << endl;
                    cout << "Address: " << wallets[walletCount - 1].address << endl;
                    cout << "Public key: " << wallets[walletCount - 1].public_key << endl;
                }
            }
        }
        else if (choice == 15) {
            // Donation report: for every charity show who donated and how much it received in total
            long long all_donated = 0;
            for (int c = first_charity; c < first_charity + charity_count && c < walletCount; c++) {
                cout << "\n" << wallets[c].owner_name << endl;
                for (block* b = chain.genesis_block; b != nullptr; b = b->next)
                    for (int i = 0; i < b->transaction_count; i++) {
                        transactions T = b->tx_list[i];
                        if (T.receiver == wallets[c].address && T.sender != coinbase_sender)   // The mining reward is not a donation
                            cout << "  " << nameOf(T.sender) << " donated " << T.amount
                            << " (block " << b->index << ")" << endl;
                    }
                cout << "  Total received: " << getDonations(chain, wallets[c].address) << endl;
                all_donated += getDonations(chain, wallets[c].address);
            }
            cout << "\nTotal donated to all charities: " << all_donated << endl;
        }
=======
		else if (choice == 10) {
			string message;
			verify_chain(chain.genesis_block, chain.current_difficulty, wallets, 3, message);
			cout << message << endl;
		}
		else if (choice == 11)
			tamper_demo(chain.genesis_block, chain.current_difficulty, wallets, 3);
		else if (choice == 12) {
			string file = readName("File name (for example chain.txt): ");
			if (saveData(file, chain, wallets, 3, waiting, count))
				cout << "Saved to " << file << endl;
			else
				cout << "Could not save\n";
				}
		else if (choice == 13) {
					string file = readName("File name to load: ");
					if (loadData(file, chain, wallets, 3, waiting, count)) {
						cout << "Loaded " << file << ". Use option 10 to verify it.\n";
						// continue payment numbers after the highest loaded id
						for (block* b = chain.genesis_block; b != nullptr; b = b->next)
							for (int i = 0; i < b->transaction_count; i++)
								if (b->tx_list[i].transaction_id >= nextId)
									nextId = b->tx_list[i].transaction_id + 1;
						for (int i = 0; i < count; i++)
							if (waiting[i].transaction_id >= nextId)
								nextId = waiting[i].transaction_id + 1;
						recordCount = 0;   // payment status list starts fresh
					}
					else
						cout << "Could not load. Nothing was changed.\n";
						}
>>>>>>> e8b0bec1f7c6be16c8c7462b148342e41fbfdcbb
        else if (choice != 0)
            cout << "Wrong choice\n";
    }
    showStatistics(stats, chain, rejected, rejectedCount);
    freeChain(chain);
    return 0;
}
