#pragma once

#include <cstdint>
#include <vector>

#include "domain/Address.hpp"
#include "domain/Bytes.hpp"
#include "domain/Hasher.hpp"
#include "domain/Transaction.hpp"

namespace minichain {

struct Block {
    std::uint64_t index = 0;
    Hash32 prevHash{};
    std::int64_t timestamp = 0;  // segundos
    Address miner;               // recibe la recompensa
    Hash32 txDigest{};           // hash de las transacciones en orden (sin Merkle)
    std::uint64_t nonce = 0;     // lo que varía la minería
    std::vector<Transaction> txs;
    Hash32 hash{};

    Bytes headerPayload() const;
    Hash32 computeHash(const Hasher& hasher) const;

    static Hash32 digestOf(const std::vector<Transaction>& txs, const Hasher& hasher);
};

}  // namespace minichain
