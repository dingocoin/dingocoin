// Copyright (c) 2026 The Dingocoin Core developers
// Distributed under the MIT software license.

#include "bip39.h"
#include "utilstrencodings.h"
#include "key.h"
#include "test/test_bitcoin.h"

#include <algorithm>
#include <boost/test/unit_test.hpp>

BOOST_FIXTURE_TEST_SUITE(bip39_tests, BasicTestingSetup)

BOOST_AUTO_TEST_CASE(bip39_official_english_vector)
{
    SecureString mnemonic("abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about");
    SecureString passphrase("TREZOR");
    SecureBytes seed;

    BOOST_CHECK(ValidateMnemonic(mnemonic));
    BOOST_REQUIRE(MnemonicToSeed(mnemonic, passphrase, seed));
    BOOST_CHECK_EQUAL(HexStr(seed.begin(), seed.end()),
        "c55257c360c07c72029aebc1b53c05ed0362ada38ead3e3e9efa3708e53495531f09a6987599d18264c1e1c92f2cf141630c7a3c4ab7c81b2f001698e7463b04");
}

BOOST_AUTO_TEST_CASE(bip39_rejects_invalid_phrases)
{
    BOOST_CHECK(!ValidateMnemonic(SecureString("abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon")));
    BOOST_CHECK(!ValidateMnemonic(SecureString("abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon notaword")));
    BOOST_CHECK(!ValidateMnemonic(SecureString("abandon abandon abandon")));
}

BOOST_AUTO_TEST_CASE(bip44_path_derivation)
{
    SecureBytes seed(64, 0);
    CKey external, change, otherCoin;
    BOOST_REQUIRE(DeriveBIP44PrivateKey(seed, 0, 0, 0, 0, external));
    BOOST_REQUIRE(DeriveBIP44PrivateKey(seed, 0, 0, 1, 0, change));
    BOOST_REQUIRE(DeriveBIP44PrivateKey(seed, 1, 0, 0, 0, otherCoin));
    BOOST_CHECK(external.GetPubKey() != change.GetPubKey());
    BOOST_CHECK(external.GetPubKey() != otherCoin.GetPubKey());
    BOOST_CHECK(!DeriveBIP44PrivateKey(seed, 0, 0, 2, 0, external));
    BOOST_CHECK(!DeriveBIP44PrivateKey(seed, 0, 0x80000000, 0, 0, external));
}

BOOST_AUTO_TEST_CASE(dingocoin_bip44_uses_dogecoin_compatible_coin_type)
{
    SecureBytes seed(64, 0);
    CKey dedicated, generic;
    BOOST_REQUIRE(DeriveDingocoinBIP44PrivateKey(seed, 0, 0, 0, dedicated));
    BOOST_REQUIRE(DeriveBIP44PrivateKey(seed, 3, 0, 0, 0, generic));
    BOOST_CHECK(dedicated.GetPubKey() == generic.GetPubKey());
}

BOOST_AUTO_TEST_CASE(bip39_generate_and_validate)
{
    SecureString mnemonic;
    BOOST_REQUIRE(GenerateMnemonic(mnemonic, 128));
    BOOST_CHECK_EQUAL(std::count(mnemonic.begin(), mnemonic.end(), ' ') + 1, 12);
    BOOST_CHECK(ValidateMnemonic(mnemonic));
    BOOST_CHECK(!GenerateMnemonic(mnemonic, 129));
}

BOOST_AUTO_TEST_SUITE_END()
