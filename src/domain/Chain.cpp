#include "domain/Chain.hpp"

#include <algorithm>
#include <utility>

#include "domain/BlockRules.hpp"

namespace minichain {

Chain::Chain(Block genesis) {
    blocks_.push_back(std::move(genesis));
}

void Chain::append(Block block) {
    blocks_.push_back(std::move(block));
}

std::vector<BlockStatus> Chain::validate(const Hasher& hasher, const Signer& signer,
                                         unsigned difficultyBits) const {
    std::vector<BlockStatus> statuses;
    statuses.reserve(blocks_.size());

    const Block& genesis = blocks_.front();
    if (genesis.computeHash(hasher) != genesis.hash) {
        statuses.push_back({false, "el hash guardado no coincide con el contenido"});
    } else {
        statuses.push_back({true, {}});
    }

    for (std::size_t i = 1; i < blocks_.size(); ++i) {
        const Block& block = blocks_[i];
        const Block& previous = blocks_[i - 1];

        // Primero los fallos propios del bloque; si no tiene, hereda la invalidez del anterior.
        if (block.index != i) {
            statuses.push_back({false, "índice fuera de orden"});
        } else if (block.prevHash != previous.hash) {
            statuses.push_back({false, "prevHash no coincide con el hash del bloque anterior"});
        } else if (const ValidationResult r = checkBlockIntegrity(block, hasher, signer, difficultyBits); !r) {
            statuses.push_back({false, r.reason()});
        } else if (!statuses.back().valid) {
            statuses.push_back({false, "depende de un bloque inválido"});
        } else {
            statuses.push_back({true, {}});
        }
    }
    return statuses;
}

bool Chain::isValid(const Hasher& hasher, const Signer& signer, unsigned difficultyBits) const {
    const auto statuses = validate(hasher, signer, difficultyBits);
    return std::all_of(statuses.begin(), statuses.end(), [](const BlockStatus& s) { return s.valid; });
}

}  // namespace minichain
