#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "domain/Block.hpp"
#include "domain/EventSink.hpp"
#include "domain/Hasher.hpp"

namespace minichain {

struct MiningConfig {
    unsigned difficultyBits = 0;     // bits iniciales que deben ser 0
    std::uint64_t sampleEvery = 1;   // cada cuántos intentos se emite MiningProgress
};

unsigned leadingZeroBits(const Hash32& hash);
bool meetsDifficulty(const Hash32& hash, unsigned difficultyBits);

// Incrementa block.nonce desde 0 hasta que el hash cumpla la dificultad; fija block.hash.
// Devuelve el número de intentos. block.txDigest debe estar ya calculado.
std::uint64_t mine(Block& block, const Hasher& hasher, const MiningConfig& config,
                   EventSink& sink, const std::optional<std::string>& node);

}  // namespace minichain
