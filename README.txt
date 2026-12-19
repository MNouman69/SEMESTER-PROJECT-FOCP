================================================================================
                                  KHAIRCHAIN
        A Console Blockchain Simulator for Charity Donations (C++)
================================================================================

  "Every act of giving, sealed forever."

  Course     : CS-110 Fundamentals of Computer Programming (FOCP)
  University : NUST, SEECS
  Language   : C++11, single file (Khairchain.cpp)
  Libraries  : None (hashing and signatures are written by us)
  Repository : https://github.com/MNouman69/SEMESTER-PROJECT-FOCP


--------------------------------------------------------------------------------
TABLE OF CONTENTS
--------------------------------------------------------------------------------
  1. About
  2. Team
  3. Features
  4. Build and Run
  5. Starting State
  6. Menu
  7. Quick Start
  8. Sample Output
  9. How It Works
 10. Chain Verifier (checks a-f)
 11. Tamper Demo
 12. Save and Load
 13. Limits
 14. Code Layout


--------------------------------------------------------------------------------
1. ABOUT
--------------------------------------------------------------------------------
KhairChain simulates a small blockchain where donors send coins to charities.
Payments wait in a pool, a miner packs them into a block, and a verifier can
check the whole chain and name the exact block and reason if anything was
changed.

Project rules:
  - Structs only (no classes)
  - No external libraries for hashing or signatures
  - Blocks are stored as a linked list on the heap and freed with freeChain


--------------------------------------------------------------------------------
2. TEAM
--------------------------------------------------------------------------------
  Raheel Khan (CMS 585476)
      Mempool and fee sorting, createTransaction + rejects, chain explorer,
      statistics, menu and input checks, README

  Muhammad Nouman Khan (CMS 589719)
      Hash and block hash, Merkle root, wallets and keys, toy digital
      signatures, chain verifier (a-f), tamper demo

  Manal Mahfooz Raja (CMS 593630)
      Genesis block, linked chain and freeChain, mining and coinbase,
      halving and supply cap, balance updates, save and load

  Every member can explain every module in the viva.


--------------------------------------------------------------------------------
3. FEATURES
--------------------------------------------------------------------------------
  [*] Custom 64-bit hash with a team seed (16-character hex output)
  [*] Merkle root for the transactions in every block
  [*] Wallets with toy RSA keys and digital signatures on every payment
  [*] Proof-of-work mining (difficulty 3) with coinbase reward plus fees
  [*] Reward halving every 10 blocks and a 1000-coin supply cap
  [*] Mempool sorted by highest fee first, with clear reject reasons
  [*] Chain verifier that stops at the first problem
  [*] Tamper demo that changes a value, catches it, then restores it
  [*] Save and load to a text file with safe loading
  [*] Statistics, explorer and donation report


--------------------------------------------------------------------------------
4. BUILD AND RUN
--------------------------------------------------------------------------------
Requirements: any C++11 (or newer) compiler.

  git clone https://github.com/MNouman69/SEMESTER-PROJECT-FOCP.git
  cd SEMESTER-PROJECT-FOCP
  g++ -std=c++11 Khairchain.cpp -o khairchain
  ./khairchain                (Windows: khairchain.exe)

Visual Studio: create an empty C++ console project, add Khairchain.cpp, then
press Ctrl + F5.


--------------------------------------------------------------------------------
5. STARTING STATE
--------------------------------------------------------------------------------
The program creates five wallets and mines the genesis block at start-up.

  Position   Wallet             Role
  --------   ----------------   -------
     0       Raheel             Donor
     1       Nouman             Donor
     2       Manal              Donor
     3       Edhi Foundation    Charity
     4       Shaukat Khanum     Charity

IMPORTANT: every wallet starts with 0 coins. Coins only come from mining
rewards, so mine a block first (option 4) before anyone can donate.


--------------------------------------------------------------------------------
6. MENU
--------------------------------------------------------------------------------
   1   Donate to a charity (creates, signs and queues a payment)
   2   Show waiting payments (highest fee first)
   3   Show rejected payments and why
   4   Mine a block (miner gets reward + fees)
   5   Show balances and blocks
   6   Block details (hash, previous hash, Merkle root, nonce, payments)
   7   Transaction history of a wallet
   8   Statistics
   9   Payment status (pending / confirmed / rejected)
  10   Verify chain
  11   Tamper demo
  12   Save to file
  13   Load from file
  14   Create a new wallet
  15   Donation report for each charity
   0   Exit


--------------------------------------------------------------------------------
7. QUICK START
--------------------------------------------------------------------------------
  Step 1: Choose 4 and enter a miner name (for example Raheel).
          This mines block 1 and gives Raheel 50 coins.
  Step 2: Choose 1 and donate from Raheel to Edhi Foundation with an amount
          and a fee.
  Step 3: Choose 2 to see the waiting payment, then 4 to mine it into a block.
  Step 4: Choose 10 to verify the chain, then 11 to watch the tamper demo.


--------------------------------------------------------------------------------
8. SAMPLE OUTPUT
--------------------------------------------------------------------------------
(Hashes, nonces and times change on every run.)

  Enter choice: 4
  Miner name: Raheel
  Block 1 mined
  Nonce: 2678 | Attempts: 2679 | Time: 0.002817 seconds
  Hash: 0007e142fb9adc7b
  Coinbase: 50 coins to 25e96f2859974822

  Option 5:
  Raheel: 50
  Nouman: 0
  Manal: 0
  Edhi Foundation: 0
  Shaukat Khanum: 0
  Block 0 | txs: 0 | prev: 0000000000000000 | hash: 000768e8bc017d96
  Block 1 | txs: 1 | prev: 000768e8bc017d96 | hash: 0007e142fb9adc7b


--------------------------------------------------------------------------------
9. HOW IT WORKS
--------------------------------------------------------------------------------
Hash function (compute_seal, compute_hash)
  Starts from a team seed (the sum of our three CMS numbers). For each
  character it applies XOR, multiplication by a prime and a right shift, then
  runs final mixing steps. The result is a fixed 16-character hex string.
  The same input always gives the same output, and a one-character change
  flips about half the bits (average 32.1 of 64 bits over 5000 test strings).

Transactions and blocks
  - A transaction holds id, sender, receiver, amount, fee, timestamp and
    signature.
  - hash_transaction joins the fields with "|" so they cannot merge together.
  - A block holds index, timestamp, previous hash, Merkle root, nonce,
    difficulty, its own hash, its transactions and a pointer to the next block.
  - The genesis block (index 0) also hashes the team name, members and
    message, so changing any of them breaks the whole chain.

Merkle root (merkle_root)
  Transaction hashes are paired and hashed level by level until one hash is
  left. If a level has an odd number of hashes, the last one is paired with
  itself. An empty block uses the hash of empty text.

Wallets and signatures (toy RSA)
  - create_wallet picks two primes, sets modulus = p x q, uses public key
    65537 and finds the matching private key.
  - The wallet address is the hash of "public_key|modulus".
  - sign_transaction computes: fingerprint ^ private_key mod modulus.
    verify_transaction checks it with the public key using modular_power.
  - This is a teaching toy, not real security.

Mining and rewards (mineBlock)
  - The miner repeats nonce++ until the block hash starts with "000"
    (difficulty 3).
  - The first transaction in every mined block is the coinbase: reward plus
    all fees, sent from COINBASE (no wallet, no signature).

      Starting reward : 50 coins
      Halving         : every 10 blocks
      Supply cap      : 1000 coins (the last reward is lowered so the cap
                        is never passed)

Mempool and rejected payments
  Waiting payments are sorted by fee, highest first. A payment is rejected
  with a reason, for example:
    - Sender or receiver does not exist
    - You cannot send money to yourself
    - A charity cannot donate / you can only donate to a charity
    - Amount must be more than 0 / fee cannot be negative
    - Not enough balance / waiting list is full
  Before mining, removeBadWaiting removes any payment that was edited or can
  no longer be paid.


--------------------------------------------------------------------------------
10. CHAIN VERIFIER (checks a-f)
--------------------------------------------------------------------------------
verify_chain walks the chain from genesis and stops at the FIRST problem,
reporting the block number and the exact reason.

  Check   Function                              What it proves
  -----   -----------------------------------   ------------------------------
    a     check_hash                            Stored hash matches the data
    b     check_link, check_genesis_link        Each block points to the hash
                                                of the block before it
    c     check_proof_of_work                   Hash has enough leading zeros
    d     check_merkle                          Transactions match the Merkle
                                                root
    e     check_signatures                      Every payment was signed by
                                                its sender
    f     check_double_spend, check_balances    No repeated id, no balance
                                                below zero


--------------------------------------------------------------------------------
11. TAMPER DEMO
--------------------------------------------------------------------------------
Needs at least one block with a payment. It changes one value at a time, runs
the verifier, shows what was caught, then restores the value:

    1. Amount
    2. Signature
    3. Nonce
    4. Previous hash
    5. Merkle root

At the end the chain is verified again and is valid.


--------------------------------------------------------------------------------
12. SAVE AND LOAD
--------------------------------------------------------------------------------
  - saveData writes wallets, every block with its transactions, and the
    waiting payments to a text file that ends with END.
  - loadData reads into temporary variables first, so a damaged or hand-edited
    file does not change the running chain or leak memory.
  - Balances are not saved; they are recalculated from the chain.
  - The chain is verified automatically after loading.

  NOTE: the save file stores private keys in plain text. This is fine for a
  classroom simulation but never for a real system.


--------------------------------------------------------------------------------
13. LIMITS
--------------------------------------------------------------------------------
  Wallets                                        10
  Transactions per block                         100
  Waiting payments                               99
  Transactions tracked (double-spend check)      1000
  Total coin supply                              1000


--------------------------------------------------------------------------------
14. CODE LAYOUT (Khairchain.cpp)
--------------------------------------------------------------------------------
  1. Hash functions, transactions and block structs
  2. Merkle root
  3. Modular arithmetic, primes, wallets, signatures
  4. Chain verifier (a-f) and tamper demo
  5. Reward rules (halving and supply cap)
  6. Genesis block, blockchain struct, linked list helpers, freeChain
  7. Mining and coinbase, balance updates
  8. Save and load
  9. Menu helpers, statistics, mempool checks and main()


================================================================================
        Made at NUST SEECS | CS-110 Fundamentals of Computer Programming
================================================================================
