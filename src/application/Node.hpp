#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "domain/AccountState.hpp"
#include "domain/Block.hpp"
#include "domain/Chain.hpp"
#include "domain/EventSink.hpp"
#include "domain/Hasher.hpp"
#include "domain/Signer.hpp"
#include "domain/Transaction.hpp"
#include "domain/ValidationResult.hpp"

namespace minichain {

struct NodeConfig {
    unsigned difficultyBits = 0;
    std::uint64_t blockReward = 0;
    std::uint64_t miningSampleEvery = 1;
};

// Un participante de la red: su propia cadena, su propio estado de cuentas y sus transacciones pendientes.
class Node {
public:
    Node(std::string id, const Block& genesis, AccountState genesisState, NodeConfig config,
         const Hasher& hasher, const Signer& signer, EventSink& sink);

    const std::string& id() const { return id_; }
    const Chain& chain() const { return chain_; }
    const AccountState& state() const { return state_; }

    // Valida contra el estado + pendientes y, si pasa, la guarda para el próximo bloque.
    ValidationResult submitTransaction(const Transaction& tx);

    // Empaqueta las pendientes, mina, aplica y añade el bloque a la cadena local.
    Block mineBlock(const Address& miner);

    // Lo que hace un nodo al recibir un bloque difundido: validar y aceptar o rechazar.
    ValidationResult receiveBlock(const Block& block, const std::string& from);

    // Revisa la cadena local completa y emite el estado de cada bloque.
    bool validateChain();

    // --- Solo para el guion del ataque (nodo deshonesto) ---
    void tamperTransactionAmount(std::size_t blockIndex, std::size_t txIndex, std::uint64_t newAmount);
    Block remineBlock(std::size_t blockIndex);

private:
    ValidationResult checkIncoming(const Block& block, AccountState& next) const;
    void prunePending();
    void emitBlockMined(const Block& block, std::uint64_t attempts, std::int64_t millis, bool rewrite);

    std::string id_;
    Chain chain_;
    AccountState state_;
    NodeConfig config_;
    const Hasher& hasher_;
    const Signer& signer_;
    EventSink& sink_;
    std::vector<Transaction> pending_;
};

}  // namespace minichain
