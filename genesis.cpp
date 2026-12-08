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