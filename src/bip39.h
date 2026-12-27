// Copyright (c) 2026 The Dingocoin Core developers
// Distributed under the MIT software license.
#ifndef DINGOCOIN_BIP39_H
#define DINGOCOIN_BIP39_H

#include "support/allocators/secure.h"
#include "key.h"
#include <stdint.h>
#include <string>
#include <vector>

typedef std::vector<unsigned char, secure_allocator<unsigned char> > SecureBytes;

// Dingocoin deliberately uses Dogecoin's BIP44 coin type for seed/address
// compatibility with Dogecoin wallets.
static const uint32_t DINGO_BIP44_COIN_TYPE = 3;

// Generate a BIP39 mnemonic using 128-256 bits of cryptographically secure entropy.
// strength must be one of 128, 160, 192, 224, or 256.
bool GenerateMnemonic(SecureString& mnemonic, unsigned int strength = 128);

// Validate word count, English word-list membership, and BIP39 checksum.
// Input must be UTF-8 NFKD-normalized; the English list itself is ASCII.
bool ValidateMnemonic(const SecureString& mnemonic);

// Derive the 64-byte BIP39 seed using PBKDF2-HMAC-SHA512 (2048 rounds).
// Both mnemonic and passphrase MUST be NFKD-normalized by the caller as required by BIP39.
bool MnemonicToSeed(const SecureString& mnemonic, const SecureString& passphrase, SecureBytes& seed);

// Derive a BIP44 private key at m/44'/coin_type'/account'/change/index.
// coinType, account, and addressIndex must be below the hardened-key boundary.
bool DeriveBIP44PrivateKey(const SecureBytes& seed, uint32_t coinType, uint32_t account,
    uint32_t change, uint32_t addressIndex, CKey& keyOut);

// Derive a Dingocoin key using the Dogecoin-compatible SLIP-0044 coin type 3.
bool DeriveDingocoinBIP44PrivateKey(const SecureBytes& seed, uint32_t account,
    uint32_t change, uint32_t addressIndex, CKey& keyOut);

#endif // DINGOCOIN_BIP39_H
