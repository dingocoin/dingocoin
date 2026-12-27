# BIP39 wallet recovery

## Scope

Add an optional, interoperable BIP39/BIP32/BIP44 recovery workflow to Dingocoin Core. Existing non-HD and legacy HD wallets must retain their current behavior.

The default recovery phrase is 12 English words (128 bits of entropy). The phrase is not the wallet encryption passphrase.

## Derivation and compatibility

- BIP39 uses the official 2048-word English list, checksum validation, and PBKDF2-HMAC-SHA512 with 2048 rounds.
- The BIP39 seed is 64 bytes and is passed directly to the existing BIP32 master-key implementation.
- Dingocoin intentionally uses Dogecoin's BIP44 coin type **3**:
  - Receive: `m/44'/3'/account'/0/index`
  - Change: `m/44'/3'/account'/1/index`
- Reusing Dogecoin's registered coin type 3 means the same mnemonic and passphrase produce the same BIP44 private keys as Dogecoin at the same account/change/index paths. Dingocoin and Dogecoin currently share the same mainnet and testnet Base58 P2PKH, P2SH, WIF, and extended-key prefixes, so the resulting address and extended-key strings are also identical. The two blockchains remain separate; a payment on one network is not a payment on the other.
- No separate Dingocoin SLIP-0044 registration is intended because compatibility with Dogecoin is the explicit design choice.

## Implemented

- Official BIP39 English word list.
- Secure entropy-to-mnemonic generation, phrase word/checksum validation, and PBKDF2-HMAC-SHA512 seed derivation.
- Generic BIP44 derivation plus a Dingocoin wrapper fixed to coin type 3.
- BIP39 wallet create/restore methods that validate before changing wallet state, clear temporary seed buffers, and replace only a fresh wallet's initial default/keypool keys.
- Qt WalletModel create/restore entry points that normalize mnemonic and passphrase input using Unicode NFKD.
- Versioned HD-chain metadata for BIP39 mode, coin type, account, and independent external/internal child counters. Legacy chain records remain readable.
- Separate external and internal keypool index ranges. Receive keys use change=0; transaction change keys use change=1, including Qt transaction creation and wallet RPC transaction paths.
- Separate persisted 64-byte BIP39 seed record. Encrypted wallets encrypt the seed using the wallet master key in the same database transaction as private-key encryption.
- Encrypted wallet loading rejects a plaintext BIP39 seed record.
- BIP39 seed assignment refuses to overwrite an existing seed, legacy HD wallet, or wallet containing private keys.
- Existing legacy HD key derivation remains on its original code path.

## Remaining work

- Add visible Qt wallet creation/recovery screens that call the WalletModel entry points. The WalletModel now performs Unicode NFKD normalization at its input boundary; direct core API callers must still provide normalized strings.
- Restores now mark the first BIP44 key with an unknown birthday and reset the persisted best-block locator to genesis, forcing a full rescan on the next wallet startup. Add a visible UI notice/progress flow and handle pruned-node limitations.
- Add RPC support if desired, with no mnemonic/seed logging or command-line exposure.
- Add wallet-level tests for encrypted and unencrypted persistence, close/reopen recovery, external/internal keypool separation, and legacy-wallet compatibility.
- Build and run the complete CI matrix. Current runs are queued; no passing result is claimed.

## Security requirements

- Never persist a mnemonic.
- Never persist a plaintext BIP39 seed in an encrypted wallet.
- Never log or expose mnemonic/passphrase/seed material in RPC errors or command-line arguments.
- Cleanse entropy, mnemonic, passphrase, and seed buffers as soon as practical.
- Recovery must validate the phrase before mutating wallet state and must not silently merge a seed into an existing wallet.
