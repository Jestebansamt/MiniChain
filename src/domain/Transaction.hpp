#pragma once

#include <cstdint>

#include "domain/Address.hpp"
#include "domain/Bytes.hpp"
#include "domain/Hasher.hpp"
#include "domain/Signer.hpp"

namespace minichain {

struct Transaction {
    Bytes senderPublicKey;
    Address to;
    std::uint64_t amount = 0;
    std::uint64_t nonce = 0;  // nº de transacciones previas del emisor: impide el replay
    Bytes signature;

    Bytes signingPayload() const;  // todo excepto la firma
    Bytes serialize() const;       // payload + firma (entra en el txDigest del bloque)

    Hash32 signingHash(const Hasher& hasher) const;
    Hash32 id(const Hasher& hasher) const;
    Address sender(const Hasher& hasher) const;
    bool hasValidSignature(const Hasher& hasher, const Signer& signer) const;
};

}  // namespace minichain
