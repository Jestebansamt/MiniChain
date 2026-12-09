#pragma once

#include "domain/Bytes.hpp"

namespace minichain {

// Puerto: la función hash entra al dominio desde infraestructura.
class Hasher {
public:
    virtual ~Hasher() = default;
    virtual Hash32 sha256(const Bytes& data) const = 0;
};

}  // namespace minichain
