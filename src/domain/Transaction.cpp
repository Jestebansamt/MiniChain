#include "domain/Transaction.hpp"

namespace minichain {

// Orden firmado: senderPublicKey (var) | to (20 B) | amount (u64) | nonce (u64).
Bytes Transaction::signingPayload() const {
    ByteWriter w;
    w.var(senderPublicKey).fixed(to.bytes).u64(amount).u64(nonce);
    return w.bytes();
}

// Serialización completa: los mismos campos en el mismo orden + signature (var).
Bytes Transaction::serialize() const {
    ByteWriter w;
    w.var(senderPublicKey).fixed(to.bytes).u64(amount).u64(nonce).var(signature);
    return w.bytes();
}

Hash32 Transaction::signingHash(const Hasher& hasher) const {
    return hasher.sha256(signingPayload());
}

Hash32 Transaction::id(const Hasher& hasher) const {
    return hasher.sha256(serialize());
}

Address Transaction::sender(const Hasher& hasher) const {
    return Address::fromPublicKey(senderPublicKey, hasher);
}

bool Transaction::hasValidSignature(const Hasher& hasher, const Signer& signer) const {
    return signer.verify(senderPublicKey, signingHash(hasher), signature);
}

}  // namespace minichain
