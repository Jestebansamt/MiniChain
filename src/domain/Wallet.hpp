#pragma once

#include <cstdint>
#include <string>

#include "domain/Address.hpp"
#include "domain/Hasher.hpp"
#include "domain/Signer.hpp"
#include "domain/Transaction.hpp"

namespace minichain {

class Wallet {
public:
    static Wallet create(std::string name, const Signer& signer, const Hasher& hasher);

    const std::string& name() const { return name_; }
    const Address& address() const { return address_; }
    const Bytes& publicKey() const { return keys_.publicKey; }

    Transaction pay(const Address& to, std::uint64_t amount, std::uint64_t nonce,
                    const Signer& signer, const Hasher& hasher) const;

private:
    Wallet(std::string name, KeyPair keys, Address address);

    std::string name_;
    KeyPair keys_;
    Address address_;
};

}  // namespace minichain
