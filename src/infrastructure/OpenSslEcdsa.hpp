#pragma once

#include "domain/Signer.hpp"

namespace minichain {

// Adaptador del puerto Signer: ECDSA sobre secp256k1 con OpenSSL 3.
// Clave pública: punto comprimido (33 B). Clave privada: DER. Firma: DER.
class OpenSslEcdsa final : public Signer {
public:
    KeyPair generateKeyPair() const override;
    Bytes sign(const Bytes& privateKey, const Hash32& digest) const override;
    bool verify(const Bytes& publicKey, const Hash32& digest, const Bytes& signature) const override;
};

}  // namespace minichain
