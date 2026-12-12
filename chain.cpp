#include<iostream>
#include<string>
#include<new>
using namespace std;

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
