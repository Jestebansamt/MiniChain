#include "domain/Address.hpp"

#include <algorithm>

namespace minichain {

Address Address::fromPublicKey(const Bytes& publicKey, const Hasher& hasher) {
    const Hash32 digest = hasher.sha256(publicKey);
    Address address;
    std::copy_n(digest.begin(), address.bytes.size(), address.bytes.begin());
    return address;
}

}  // namespace minichain
