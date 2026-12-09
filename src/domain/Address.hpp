#pragma once

#include <array>
#include <compare>
#include <cstdint>
#include <string>

#include "domain/Bytes.hpp"
#include "domain/Hasher.hpp"

namespace minichain {

// Dirección de una cuenta: primeros 20 bytes de SHA-256(clave pública serializada).
struct Address {
    std::array<std::uint8_t, 20> bytes{};

    static Address fromPublicKey(const Bytes& publicKey, const Hasher& hasher);
    std::string hex() const { return toHex(bytes); }

    auto operator<=>(const Address&) const = default;
};

}  // namespace minichain
