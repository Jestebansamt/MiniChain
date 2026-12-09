#pragma once

#include "domain/Bytes.hpp"

namespace minichain {

struct KeyPair {
    Bytes privateKey;  // opaco para el dominio: solo el Signer lo interpreta
    Bytes publicKey;
};

// Puerto: firma digital (ECDSA secp256k1 en la implementación real).
// Se firma un digest ya calculado; verify devuelve false ante firmas o claves malformadas.
class Signer {
public:
    virtual ~Signer() = default;
    virtual KeyPair generateKeyPair() const = 0;
    virtual Bytes sign(const Bytes& privateKey, const Hash32& digest) const = 0;
    virtual bool verify(const Bytes& publicKey, const Hash32& digest, const Bytes& signature) const = 0;
};

}  // namespace minichain
