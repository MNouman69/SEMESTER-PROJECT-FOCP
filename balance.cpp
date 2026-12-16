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