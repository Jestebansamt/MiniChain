// Test 3 (hito 4): nonce repetido o saldo insuficiente es rechazado.
#include <gtest/gtest.h>

#include <string>

#include "domain/AccountState.hpp"
#include "domain/Wallet.hpp"
#include "infrastructure/OpenSslEcdsa.hpp"
#include "infrastructure/OpenSslSha256.hpp"

using namespace minichain;

TEST(AccountState, NonceRepetidoOSaldoInsuficienteEsRechazado) {
    OpenSslSha256 hasher;
    OpenSslEcdsa signer;
    const Wallet alice = Wallet::create("Alice", signer, hasher);
    const Wallet bob = Wallet::create("Bob", signer, hasher);
    AccountState state = AccountState::fromGenesis({{alice.address(), 100}});

    const Transaction pay30 = alice.pay(bob.address(), 30, 0, signer, hasher);
    ASSERT_TRUE(state.applyTransaction(pay30, hasher, signer).isOk());

    const ValidationResult replay = state.applyTransaction(pay30, hasher, signer);
    EXPECT_FALSE(replay.isOk());
    EXPECT_NE(replay.reason().find("nonce incorrecto"), std::string::npos);

    const ValidationResult tooMuch =
        state.applyTransaction(alice.pay(bob.address(), 500, 1, signer, hasher), hasher, signer);
    EXPECT_FALSE(tooMuch.isOk());
    EXPECT_NE(tooMuch.reason().find("saldo insuficiente"), std::string::npos);

    EXPECT_EQ(state.account(alice.address()).balance, 70u);
    EXPECT_EQ(state.account(bob.address()).balance, 30u);
}
