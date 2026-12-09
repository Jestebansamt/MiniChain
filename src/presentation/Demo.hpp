#pragma once

#include <cstdint>

#include "domain/EventSink.hpp"

namespace minichain {

struct DemoOptions {
    unsigned difficultyBits = 22;            // ~4 millones de intentos: un par de segundos por bloque
    std::uint64_t miningSampleEvery = 100000;
    std::uint64_t blockReward = 25;
};

// El escenario guionado completo:
// wallets → transacciones → minado → difusión → un nodo manipula un bloque viejo → los otros lo rechazan.
void runDemo(const DemoOptions& options, EventSink& sink);

}  // namespace minichain
