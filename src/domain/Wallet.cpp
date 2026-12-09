#include "domain/Wallet.hpp"

#include <utility>

namespace minichain {

Wallet::Wallet(std::string name, KeyPair keys, Address address)
    : name_(std::move(name)), keys_(std::move(keys)), address_(address) {}

Wallet Wallet::create(std::string name, const Signer& signer, const Hasher& hasher) {
    KeyPair keys = signer.generateKeyPair();
    const Address address = Address::fromPublicKey(keys.publicKey, hasher);
    return Wallet(std::move(name), std::move(keys), address);
}

Transaction Wallet::pay(const Address& to, std::uint64_t amount, std::uint64_t nonce,
                        const Signer& signer, const Hasher& hasher) const {
    Transaction tx;
    tx.senderPublicKey = keys_.publicKey;
    tx.to = to;
    tx.amount = amount;
    tx.nonce = nonce;
    tx.signature = signer.sign(keys_.privateKey, tx.signingHash(hasher));
    return tx;
}

}  // namespace minichain
