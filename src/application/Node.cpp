#include "application/Node.hpp"

#include <chrono>
#include <stdexcept>
#include <utility>

#include "domain/BlockRules.hpp"
#include "domain/ProofOfWork.hpp"

namespace minichain {

namespace {

std::int64_t nowSeconds() {
    using namespace std::chrono;
    return duration_cast<seconds>(system_clock::now().time_since_epoch()).count();
}

std::vector<std::string> txIds(const Block& block, const Hasher& hasher) {
    std::vector<std::string> ids;
    for (const Transaction& tx : block.txs) {
        ids.push_back(toHex(tx.id(hasher)));
    }
    return ids;
}

}  // namespace

Node::Node(std::string id, const Block& genesis, AccountState genesisState, NodeConfig config,
           const Hasher& hasher, const Signer& signer, EventSink& sink)
    : id_(std::move(id)),
      chain_(genesis),
      state_(std::move(genesisState)),
      config_(config),
      hasher_(hasher),
      signer_(signer),
      sink_(sink) {
    sink_.emit(Event("NodeStarted", id_).set("genesisHash", toHex(genesis.hash)));
}

ValidationResult Node::submitTransaction(const Transaction& tx) {
    AccountState projected = state_;
    for (const Transaction& p : pending_) {
        projected.applyTransaction(p, hasher_, signer_);
    }
    const ValidationResult result = projected.applyTransaction(tx, hasher_, signer_);

    Event event(result ? "TransactionSubmitted" : "TransactionRejected", id_);
    event.set("txId", toHex(tx.id(hasher_)))
        .set("from", tx.sender(hasher_).hex())
        .set("to", tx.to.hex())
        .set("amount", tx.amount)
        .set("nonce", tx.nonce)
        .set("signature", toHex(tx.signature));
    if (!result) {
        event.set("reason", result.reason());
    } else {
        pending_.push_back(tx);
    }
    sink_.emit(event);
    return result;
}

Block Node::mineBlock(const Address& miner) {
    Block block;
    block.index = chain_.tip().index + 1;
    block.prevHash = chain_.tip().hash;
    block.timestamp = nowSeconds();
    block.miner = miner;
    block.txs = pending_;
    block.txDigest = Block::digestOf(block.txs, hasher_);

    const auto start = std::chrono::steady_clock::now();
    const std::uint64_t attempts =
        mine(block, hasher_, {config_.difficultyBits, config_.miningSampleEvery}, sink_, id_);
    const auto millis =
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();

    // El minero aplica su bloque con las mismas reglas que exigirá a los demás.
    AccountState next = state_;
    if (const ValidationResult r = next.applyBlock(block, config_.blockReward, hasher_, signer_); !r) {
        throw std::logic_error("el nodo minó un bloque inválido: " + r.reason());
    }
    state_ = std::move(next);
    chain_.append(block);
    pending_.clear();

    emitBlockMined(block, attempts, millis, false);
    return block;
}

ValidationResult Node::checkIncoming(const Block& block, AccountState& next) const {
    if (ValidationResult r = checkBlockIntegrity(block, hasher_, signer_, config_.difficultyBits); !r) {
        return r;
    }
    const Block& tip = chain_.tip();
    if (block.index != tip.index + 1) {
        return ValidationResult::fail("índice " + std::to_string(block.index) +
                                      " inesperado: la cadena local llega a " + std::to_string(tip.index));
    }
    if (block.prevHash != tip.hash) {
        return ValidationResult::fail("prevHash no coincide con el último bloque local");
    }
    return next.applyBlock(block, config_.blockReward, hasher_, signer_);
}

ValidationResult Node::receiveBlock(const Block& block, const std::string& from) {
    AccountState next = state_;
    const ValidationResult result = checkIncoming(block, next);

    Event event(result ? "BlockAccepted" : "BlockRejected", id_);
    event.set("index", block.index).set("hash", toHex(block.hash)).set("from", from);
    if (result) {
        state_ = std::move(next);
        chain_.append(block);
        prunePending();
    } else {
        event.set("reason", result.reason());
    }
    sink_.emit(event);
    return result;
}

bool Node::validateChain() {
    const std::vector<BlockStatus> statuses = chain_.validate(hasher_, signer_, config_.difficultyBits);
    std::vector<std::string> texts;
    bool allValid = true;
    for (const BlockStatus& s : statuses) {
        texts.push_back(s.valid ? "ok" : s.reason);
        allValid = allValid && s.valid;
    }
    sink_.emit(Event("ChainValidated", id_).set("valid", allValid).set("statuses", std::move(texts)));
    return allValid;
}

void Node::tamperTransactionAmount(std::size_t blockIndex, std::size_t txIndex, std::uint64_t newAmount) {
    Block& block = chain_.blockForTampering(blockIndex);
    Transaction& tx = block.txs.at(txIndex);
    const std::string oldTxId = toHex(tx.id(hasher_));
    const std::uint64_t oldAmount = tx.amount;
    tx.amount = newAmount;

    sink_.emit(Event("ChainTampered", id_)
                   .set("index", block.index)
                   .set("txIndex", static_cast<std::uint64_t>(txIndex))
                   .set("field", "amount")
                   .set("oldValue", oldAmount)
                   .set("newValue", newAmount)
                   .set("oldTxId", oldTxId)
                   .set("newTxId", toHex(tx.id(hasher_)))
                   .set("storedHash", toHex(block.hash))
                   .set("storedTxDigest", toHex(block.txDigest))
                   .set("recomputedTxDigest", toHex(Block::digestOf(block.txs, hasher_))));
}

Block Node::remineBlock(std::size_t blockIndex) {
    Block& block = chain_.blockForTampering(blockIndex);
    block.txDigest = Block::digestOf(block.txs, hasher_);

    const auto start = std::chrono::steady_clock::now();
    const std::uint64_t attempts =
        mine(block, hasher_, {config_.difficultyBits, config_.miningSampleEvery}, sink_, id_);
    const auto millis =
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();

    emitBlockMined(block, attempts, millis, true);
    return block;
}

void Node::prunePending() {
    AccountState projected = state_;
    std::vector<Transaction> keep;
    for (const Transaction& tx : pending_) {
        if (projected.applyTransaction(tx, hasher_, signer_)) {
            keep.push_back(tx);
        }
    }
    pending_ = std::move(keep);
}

void Node::emitBlockMined(const Block& block, std::uint64_t attempts, std::int64_t millis, bool rewrite) {
    sink_.emit(Event("BlockMined", id_)
                   .set("index", block.index)
                   .set("hash", toHex(block.hash))
                   .set("prevHash", toHex(block.prevHash))
                   .set("timestamp", block.timestamp)
                   .set("miner", block.miner.hex())
                   .set("txDigest", toHex(block.txDigest))
                   .set("nonce", block.nonce)
                   .set("txs", txIds(block, hasher_))
                   .set("reward", config_.blockReward)
                   .set("attempts", attempts)
                   .set("millis", millis)
                   .set("rewrite", rewrite));
}

}  // namespace minichain
