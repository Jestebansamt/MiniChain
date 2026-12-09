#include "presentation/Demo.hpp"

#include <string>
#include <vector>

#include "application/Network.hpp"
#include "application/Node.hpp"
#include "domain/AccountState.hpp"
#include "domain/Genesis.hpp"
#include "domain/Wallet.hpp"
#include "infrastructure/OpenSslEcdsa.hpp"
#include "infrastructure/OpenSslSha256.hpp"

namespace minichain {

namespace {
constexpr std::int64_t kGenesisTimestamp = 1735689600;  // 2025-01-01 00:00:00 UTC
}

void runDemo(const DemoOptions& options, EventSink& sink) {
    OpenSslSha256 hasher;
    OpenSslEcdsa signer;

    auto createWallet = [&](const std::string& name) {
        Wallet wallet = Wallet::create(name, signer, hasher);
        sink.emit(Event("WalletCreated", std::nullopt)
                      .set("name", name)
                      .set("address", wallet.address().hex())
                      .set("publicKey", toHex(wallet.publicKey())));
        return wallet;
    };

    // 1. Wallets: tres personas y una wallet de recompensas por cada nodo.
    const Wallet alice = createWallet("Alice");
    const Wallet bob = createWallet("Bob");
    const Wallet carol = createWallet("Carol");
    const Wallet minerA = createWallet("Minero A");
    const Wallet minerB = createWallet("Minero B");
    const Wallet minerC = createWallet("Minero C");

    // 2. Génesis con saldos iniciales, idéntico para todos los nodos.
    const std::vector<Allocation> allocations{{alice.address(), 100}, {bob.address(), 50}};
    const Block genesis = makeGenesis(allocations, kGenesisTimestamp, hasher);
    std::vector<std::string> allocationTexts;
    for (const Allocation& a : allocations) {
        allocationTexts.push_back(a.address.hex() + ":" + std::to_string(a.amount));
    }
    sink.emit(Event("GenesisCreated", std::nullopt)
                  .set("hash", toHex(genesis.hash))
                  .set("txDigest", toHex(genesis.txDigest))
                  .set("timestamp", genesis.timestamp)
                  .set("allocations", allocationTexts)
                  .set("difficultyBits", static_cast<std::int64_t>(options.difficultyBits))
                  .set("reward", options.blockReward));

    const AccountState genesisState = AccountState::fromGenesis(allocations);
    const NodeConfig config{options.difficultyBits, options.blockReward, options.miningSampleEvery};

    Node nodeA("nodo-A", genesis, genesisState, config, hasher, signer, sink);
    Node nodeB("nodo-B", genesis, genesisState, config, hasher, signer, sink);
    Node nodeC("nodo-C", genesis, genesisState, config, hasher, signer, sink);
    Network network(sink);
    network.add(nodeA);
    network.add(nodeB);
    network.add(nodeC);

    // 3. Ronda 1 (nodo-A): dos pagos válidos y tres intentos que la red debe rechazar.
    const Transaction aliceToBob = alice.pay(bob.address(), 30, 0, signer, hasher);
    nodeA.submitTransaction(aliceToBob);
    nodeA.submitTransaction(bob.pay(carol.address(), 15, 0, signer, hasher));

    nodeA.submitTransaction(aliceToBob);  // replay: la misma tx firmada otra vez → nonce ya usado

    Transaction redirected = aliceToBob;  // Carol cambia el destinatario de una tx firmada por Alice
    redirected.to = carol.address();
    nodeA.submitTransaction(redirected);  // → la firma ya no corresponde

    nodeA.submitTransaction(carol.pay(bob.address(), 500, 0, signer, hasher));  // → saldo insuficiente

    const Block block1 = nodeA.mineBlock(minerA.address());
    network.broadcast(nodeA, block1);

    // 4. Ronda 2 (nodo-B).
    nodeB.submitTransaction(bob.pay(alice.address(), 5, 1, signer, hasher));
    nodeB.submitTransaction(alice.pay(carol.address(), 20, 1, signer, hasher));
    const Block block2 = nodeB.mineBlock(minerB.address());
    network.broadcast(nodeB, block2);

    // 5. Ronda 3 (nodo-C).
    nodeC.submitTransaction(carol.pay(bob.address(), 10, 0, signer, hasher));
    const Block block3 = nodeC.mineBlock(minerC.address());
    network.broadcast(nodeC, block3);

    // 6. El ataque: nodo-C reescribe el pago de Alice en el bloque 1 (30 → 90).
    nodeC.tamperTransactionAmount(1, 0, 90);
    nodeC.validateChain();                         // el txDigest ya no cuadra: el bloque 1 cae y arrastra al resto
    const Block forged = nodeC.remineBlock(1);     // tapa el rastro: nuevo txDigest y nueva prueba de trabajo
    nodeC.validateChain();                         // la firma de Alice no cuadra y el bloque 2 apunta a un hash viejo
    network.broadcast(nodeC, forged);              // los nodos honestos lo rechazan

    // 7. Cierre: las copias honestas siguen intactas.
    nodeA.validateChain();
    nodeB.validateChain();
}

}  // namespace minichain
