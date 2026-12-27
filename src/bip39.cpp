// Copyright (c) 2026 The Dingocoin Core developers
// Distributed under the MIT software license.

#include "bip39.h"

#include "crypto/sha256.h"
#include "random.h"
#include "support/cleanse.h"
#include "bip39/wordlist.h"

#include <openssl/evp.h>

#include <algorithm>
#include <cctype>
#include <cstring>

namespace {
static bool IsAllowedWordCount(size_t count)
{
    return count == 12 || count == 15 || count == 18 || count == 21 || count == 24;
}

static int FindWord(const char* begin, size_t length)
{
    // The English list is small (2048 entries). A linear exact-match lookup
    // avoids prefix-ordering edge cases and is negligible at mnemonic scale.
    for (int i = 0; i < 2048; ++i) {
        const size_t wordLength = std::strlen(BIP39_ENGLISH_WORDS[i]);
        if (length == wordLength && std::memcmp(begin, BIP39_ENGLISH_WORDS[i], length) == 0)
            return i;
    }
    return -1;
}

static bool ParseMnemonic(const SecureString& mnemonic, std::vector<uint16_t>& indices)
{
    indices.clear();
    size_t pos = 0;
    while (pos < mnemonic.size()) {
        while (pos < mnemonic.size() && std::isspace(static_cast<unsigned char>(mnemonic[pos]))) ++pos;
        if (pos == mnemonic.size()) break;
        const size_t start = pos;
        while (pos < mnemonic.size() && !std::isspace(static_cast<unsigned char>(mnemonic[pos]))) ++pos;
        const int index = FindWord(mnemonic.data() + start, pos - start);
        if (index < 0) {
            if (!indices.empty()) memory_cleanse(indices.data(), indices.size() * sizeof(indices[0]));
            indices.clear();
            return false;
        }
        indices.push_back(static_cast<uint16_t>(index));
        if (indices.size() > 24) {
            memory_cleanse(indices.data(), indices.size() * sizeof(indices[0]));
            indices.clear();
            return false;
        }
    }
    return IsAllowedWordCount(indices.size());
}

static void AppendCanonicalMnemonic(const std::vector<uint16_t>& indices, SecureString& out)
{
    out.clear();
    for (size_t i = 0; i < indices.size(); ++i) {
        if (i) out.push_back(' ');
        out.append(BIP39_ENGLISH_WORDS[indices[i]]);
    }
}
} // namespace

bool GenerateMnemonic(SecureString& mnemonic, unsigned int strength)
{
    if (strength != 128 && strength != 160 && strength != 192 && strength != 224 && strength != 256)
        return false;

    const size_t entropySize = strength / 8;
    const size_t checksumBits = strength / 32;
    const size_t wordCount = (strength + checksumBits) / 11;
    SecureBytes entropy(entropySize);
    unsigned char hash[CSHA256::OUTPUT_SIZE];
    std::vector<uint16_t> indices;
    indices.reserve(wordCount);

    GetStrongRandBytes(entropy.data(), entropy.size());
    CSHA256().Write(entropy.data(), entropy.size()).Finalize(hash);

    for (size_t word = 0; word < wordCount; ++word) {
        uint16_t index = 0;
        for (size_t bit = 0; bit < 11; ++bit) {
            const size_t bitPosition = word * 11 + bit;
            bool value = false;
            if (bitPosition < strength) {
                value = (entropy[bitPosition / 8] >> (7 - (bitPosition % 8))) & 1;
            } else {
                const size_t checksumPosition = bitPosition - strength;
                value = (hash[0] >> (7 - checksumPosition)) & 1;
            }
            index = static_cast<uint16_t>((index << 1) | (value ? 1 : 0));
        }
        indices.push_back(index);
    }

    mnemonic.clear();
    for (size_t i = 0; i < indices.size(); ++i) {
        if (i) mnemonic.push_back(' ');
        mnemonic.append(BIP39_ENGLISH_WORDS[indices[i]]);
    }

    memory_cleanse(hash, sizeof(hash));
    if (!indices.empty()) memory_cleanse(indices.data(), indices.size() * sizeof(indices[0]));
    return true;
}

bool ValidateMnemonic(const SecureString& mnemonic)
{
    std::vector<uint16_t> indices;
    if (!ParseMnemonic(mnemonic, indices)) return false;

    const size_t totalBits = indices.size() * 11;
    const size_t entropyBits = (totalBits * 32) / 33;
    const size_t entropySize = entropyBits / 8;
    SecureBytes entropy(entropySize);

    size_t bitPosition = 0;
    for (size_t i = 0; i < indices.size(); ++i) {
        for (int bit = 10; bit >= 0; --bit, ++bitPosition) {
            const bool value = (indices[i] >> bit) & 1;
            if (bitPosition < entropyBits && value)
                entropy[bitPosition / 8] |= static_cast<unsigned char>(1 << (7 - (bitPosition % 8)));
        }
    }

    unsigned char hash[CSHA256::OUTPUT_SIZE];
    CSHA256().Write(entropy.data(), entropy.size()).Finalize(hash);
    bool valid = true;
    bitPosition = 0;
    for (size_t i = 0; i < indices.size(); ++i) {
        for (int bit = 10; bit >= 0; --bit, ++bitPosition) {
            if (bitPosition >= entropyBits) {
                const size_t checksumPosition = bitPosition - entropyBits;
                const bool actual = (indices[i] >> bit) & 1;
                const bool expected = (hash[checksumPosition / 8] >> (7 - (checksumPosition % 8))) & 1;
                if (actual != expected) valid = false;
            }
        }
    }

    memory_cleanse(hash, sizeof(hash));
    if (!indices.empty()) memory_cleanse(indices.data(), indices.size() * sizeof(indices[0]));
    return valid;
}

bool MnemonicToSeed(const SecureString& mnemonic, const SecureString& passphrase, SecureBytes& seed)
{
    std::vector<uint16_t> indices;
    if (!ParseMnemonic(mnemonic, indices)) return false;
    if (!ValidateMnemonic(mnemonic)) {
        if (!indices.empty()) memory_cleanse(indices.data(), indices.size() * sizeof(indices[0]));
        return false;
    }

    SecureString canonicalMnemonic;
    AppendCanonicalMnemonic(indices, canonicalMnemonic);
    SecureString salt("mnemonic");
    salt.append(passphrase);

    seed.assign(64, 0);
    const bool ok = PKCS5_PBKDF2_HMAC(canonicalMnemonic.data(), static_cast<int>(canonicalMnemonic.size()),
        reinterpret_cast<const unsigned char*>(salt.data()), static_cast<int>(salt.size()),
        2048, EVP_sha512(), static_cast<int>(seed.size()), seed.data()) == 1;

    if (!ok) {
        if (!seed.empty()) memory_cleanse(seed.data(), seed.size());
        seed.clear();
    }
    if (!indices.empty()) memory_cleanse(indices.data(), indices.size() * sizeof(indices[0]));
    return ok;
}

bool DeriveBIP44PrivateKey(const SecureBytes& seed, uint32_t coinType, uint32_t account,
    uint32_t change, uint32_t addressIndex, CKey& keyOut)
{
    const uint32_t hardened = 0x80000000;
    if (seed.size() != 64 || coinType >= hardened || account >= hardened ||
        change > 1 || addressIndex >= hardened)
        return false;

    CExtKey master, purpose, coin, accountKey, chain, child;
    master.SetMaster(seed.data(), static_cast<unsigned int>(seed.size()));
    if (!master.Derive(purpose, 44 | hardened) ||
        !purpose.Derive(coin, coinType | hardened) ||
        !coin.Derive(accountKey, account | hardened) ||
        !accountKey.Derive(chain, change) ||
        !chain.Derive(child, addressIndex))
        return false;

    keyOut = child.key;
    return true;
}

bool DeriveDingocoinBIP44PrivateKey(const SecureBytes& seed, uint32_t account,
    uint32_t change, uint32_t addressIndex, CKey& keyOut)
{
    return DeriveBIP44PrivateKey(seed, DINGO_BIP44_COIN_TYPE, account, change, addressIndex, keyOut);
}

