#include<iostream>
#include<string>
#include<ctime>
using namespace std;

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
