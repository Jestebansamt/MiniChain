#include "domain/Block.hpp"

namespace minichain {

// Lo que cubre el hash del bloque (todo excepto el propio hash), en este orden:
// index (u64) | prevHash (32 B) | timestamp (i64) | miner (20 B) | txDigest (32 B) | nonce (u64).
// Las transacciones entran a través de txDigest.
Bytes Block::headerPayload() const {
    ByteWriter w;
    w.u64(index).fixed(prevHash).i64(timestamp).fixed(miner.bytes).fixed(txDigest).u64(nonce);
    return w.bytes();
}

Hash32 Block::computeHash(const Hasher& hasher) const {
    return hasher.sha256(headerPayload());
}

// txDigest = SHA-256 de: número de transacciones (u32) | cada transacción serializada (var), en orden.
Hash32 Block::digestOf(const std::vector<Transaction>& txs, const Hasher& hasher) {
    ByteWriter w;
    w.u32(static_cast<std::uint32_t>(txs.size()));
    for (const Transaction& tx : txs) {
        w.var(tx.serialize());
    }
    return hasher.sha256(w.bytes());
}

}  // namespace minichain
