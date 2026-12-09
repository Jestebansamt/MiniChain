#pragma once

#include "domain/Block.hpp"
#include "domain/Hasher.hpp"
#include "domain/Signer.hpp"
#include "domain/ValidationResult.hpp"

namespace minichain {

// Reglas que se comprueban con el bloque solo, sin mirar la cadena ni los saldos:
// txDigest, hash guardado == recalculado, dificultad y firmas.
ValidationResult checkBlockIntegrity(const Block& block, const Hasher& hasher,
                                     const Signer& signer, unsigned difficultyBits);

}  // namespace minichain
