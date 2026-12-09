#include "domain/BlockRules.hpp"

#include <string>

#include "domain/ProofOfWork.hpp"

namespace minichain {

ValidationResult checkBlockIntegrity(const Block& block, const Hasher& hasher,
                                     const Signer& signer, unsigned difficultyBits) {
    if (Block::digestOf(block.txs, hasher) != block.txDigest) {
        return ValidationResult::fail("txDigest no coincide con las transacciones");
    }
    if (block.computeHash(hasher) != block.hash) {
        return ValidationResult::fail("el hash guardado no coincide con el contenido");
    }
    if (!meetsDifficulty(block.hash, difficultyBits)) {
        return ValidationResult::fail("el hash no cumple la dificultad (" +
                                      std::to_string(difficultyBits) + " bits en cero)");
    }
    for (std::size_t i = 0; i < block.txs.size(); ++i) {
        if (!block.txs[i].hasValidSignature(hasher, signer)) {
            return ValidationResult::fail("firma inválida en la transacción " + std::to_string(i));
        }
    }
    return ValidationResult::ok();
}

}  // namespace minichain
