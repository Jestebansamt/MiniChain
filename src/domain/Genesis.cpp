#include "domain/Genesis.hpp"

namespace minichain {

// Orden: número de asignaciones (u32) | por cada una: dirección (20 B) | monto (u64).
Hash32 allocationsDigest(const std::vector<Allocation>& allocations, const Hasher& hasher) {
    ByteWriter w;
    w.u32(static_cast<std::uint32_t>(allocations.size()));
    for (const Allocation& a : allocations) {
        w.fixed(a.address.bytes).u64(a.amount);
    }
    return hasher.sha256(w.bytes());
}

Block makeGenesis(const std::vector<Allocation>& allocations, std::int64_t timestamp, const Hasher& hasher) {
    Block genesis;
    genesis.index = 0;
    genesis.timestamp = timestamp;
    genesis.txDigest = allocationsDigest(allocations, hasher);
    genesis.hash = genesis.computeHash(hasher);
    return genesis;
}

}  // namespace minichain
