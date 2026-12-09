#pragma once

#include <memory>

#include "domain/Hasher.hpp"

namespace minichain {

// Adaptador del puerto Hasher con OpenSSL EVP. No es seguro entre hilos (no hay hilos).
class OpenSslSha256 final : public Hasher {
public:
    OpenSslSha256();
    ~OpenSslSha256() override;

    Hash32 sha256(const Bytes& data) const override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;  // el algoritmo y el contexto se crean una vez: la minería hashea millones de veces
};

}  // namespace minichain
