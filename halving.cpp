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