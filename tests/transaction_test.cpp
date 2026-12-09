// Test 2 (hito 3): una transacción con firma alterada es rechazada.
#include <gtest/gtest.h>

#include "domain/AccountState.hpp"
#include "domain/Wallet.hpp"
#include "infrastructure/OpenSslEcdsa.hpp"
#include "infrastructure/OpenSslSha256.hpp"

using namespace minichain;

TEST(Transaction, FirmaAlteradaEsRechazada) {
    OpenSslSha256 hasher;
    OpenSslEcdsa signer;
    const Wallet alice = Wallet::create("Alice", signer, hasher);
    const Wallet bob = Wallet::create("Bob", signer, hasher);
    AccountState state = AccountState::fromGenesis({{alice.address(), 100}});

    Transaction tx = alice.pay(bob.address(), 10, 0, signer, hasher);
    ASSERT_TRUE(tx.hasValidSignature(hasher, signer));
    tx.signature.back() ^= 0x01;

    const ValidationResult result = state.applyTransaction(tx, hasher, signer);
    EXPECT_FALSE(result.isOk());
    EXPECT_EQ(result.reason(), "firma inválida");
    EXPECT_EQ(state.account(alice.address()).balance, 100u);
}
