#pragma once

#include <cstdint>
#include <vector>

#include "domain/Address.hpp"
#include "domain/Block.hpp"
#include "domain/Hasher.hpp"

namespace minichain {

struct Allocation {
    Address address;
    std::uint64_t amount = 0;
};

Hash32 allocationsDigest(const std::vector<Allocation>& allocations, const Hasher& hasher);

// Bloque 0: sin transacciones ni minería. Su txDigest es el hash de los saldos
// iniciales, así que esos saldos quedan sellados por el hash del génesis.
Block makeGenesis(const std::vector<Allocation>& allocations, std::int64_t timestamp, const Hasher& hasher);

}  // namespace minichain
