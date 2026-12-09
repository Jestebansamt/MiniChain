// Test 1 (hito 1): modificar un bloque viejo hace la cadena inválida.
#include <gtest/gtest.h>

#include "domain/Chain.hpp"
#include "domain/Genesis.hpp"
#include "domain/ProofOfWork.hpp"
#include "domain/Wallet.hpp"
#include "infrastructure/OpenSslEcdsa.hpp"
#include "infrastructure/OpenSslSha256.hpp"

using namespace minichain;

namespace {
struct DiscardEvents : EventSink {
    void emit(const Event&) override {}
};
}  // namespace

TEST(Chain, ModificarUnBloqueViejoInvalidaLaCadena) {
    OpenSslSha256 hasher;
    OpenSslEcdsa signer;
    DiscardEvents events;
    const unsigned bits = 8;

    const Wallet alice = Wallet::create("Alice", signer, hasher);
    const Wallet bob = Wallet::create("Bob", signer, hasher);
    Chain chain(makeGenesis({{alice.address(), 100}}, 0, hasher));

    for (std::uint64_t nonce = 0; nonce < 3; ++nonce) {
        Block block;
        block.index = chain.tip().index + 1;
        block.prevHash = chain.tip().hash;
        block.miner = bob.address();
        block.txs = {alice.pay(bob.address(), 10, nonce, signer, hasher)};
        block.txDigest = Block::digestOf(block.txs, hasher);
        mine(block, hasher, {bits, 1'000'000}, events, std::nullopt);
        chain.append(block);
    }
    ASSERT_TRUE(chain.isValid(hasher, signer, bits));

    chain.blockForTampering(1).txs[0].amount = 99;

    EXPECT_FALSE(chain.isValid(hasher, signer, bits));
    const auto statuses = chain.validate(hasher, signer, bits);
    EXPECT_FALSE(statuses[1].valid);
    EXPECT_FALSE(statuses[3].valid);  // la invalidez se propaga a los bloques posteriores
}
