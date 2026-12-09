#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "domain/Block.hpp"
#include "domain/Hasher.hpp"
#include "domain/Signer.hpp"

namespace minichain {

struct BlockStatus {
    bool valid = true;
    std::string reason;  // vacío si es válido
};

class Chain {
public:
    explicit Chain(Block genesis);

    const std::vector<Block>& blocks() const { return blocks_; }
    const Block& tip() const { return blocks_.back(); }

    // Sin validación: quien añade (el Node) ya validó el bloque.
    void append(Block block);

    // Solo para el guion del ataque: un nodo deshonesto edita su copia local.
    Block& blockForTampering(std::size_t index) { return blocks_.at(index); }

    // Estado de cada bloque. Un bloque cuyo antecesor es inválido también lo es:
    // la invalidez se propaga hacia adelante (efecto dominó).
    std::vector<BlockStatus> validate(const Hasher& hasher, const Signer& signer, unsigned difficultyBits) const;
    bool isValid(const Hasher& hasher, const Signer& signer, unsigned difficultyBits) const;

private:
    std::vector<Block> blocks_;
};

}  // namespace minichain
