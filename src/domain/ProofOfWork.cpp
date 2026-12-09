#include "domain/ProofOfWork.hpp"

#include <bit>

namespace minichain {

unsigned leadingZeroBits(const Hash32& hash) {
    unsigned zeros = 0;
    for (std::uint8_t byte : hash) {
        if (byte == 0) {
            zeros += 8;
            continue;
        }
        zeros += static_cast<unsigned>(std::countl_zero(byte));
        break;
    }
    return zeros;
}

bool meetsDifficulty(const Hash32& hash, unsigned difficultyBits) {
    return leadingZeroBits(hash) >= difficultyBits;
}

std::uint64_t mine(Block& block, const Hasher& hasher, const MiningConfig& config,
                   EventSink& sink, const std::optional<std::string>& node) {
    for (std::uint64_t nonce = 0;; ++nonce) {
        block.nonce = nonce;
        const Hash32 hash = block.computeHash(hasher);
        const bool found = meetsDifficulty(hash, config.difficultyBits);

        if (found || nonce % config.sampleEvery == 0) {
            sink.emit(Event("MiningProgress", node)
                          .set("index", block.index)
                          .set("nonce", nonce)
                          .set("hash", toHex(hash))
                          .set("zeroBits", static_cast<std::int64_t>(leadingZeroBits(hash)))
                          .set("target", static_cast<std::int64_t>(config.difficultyBits)));
        }
        if (found) {
            block.hash = hash;
            return nonce + 1;
        }
    }
}

}  // namespace minichain
