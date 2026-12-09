#include "domain/AccountState.hpp"

#include <string>
#include <utility>

namespace minichain {

AccountState AccountState::fromGenesis(const std::vector<Allocation>& allocations) {
    AccountState state;
    for (const Allocation& a : allocations) {
        state.accounts_[a.address].balance += a.amount;
    }
    return state;
}

const Account& AccountState::account(const Address& address) const {
    static const Account empty{};
    const auto it = accounts_.find(address);
    return it == accounts_.end() ? empty : it->second;
}

ValidationResult AccountState::applyTransaction(const Transaction& tx, const Hasher& hasher,
                                                const Signer& signer) {
    if (!tx.hasValidSignature(hasher, signer)) {
        return ValidationResult::fail("firma inválida");
    }
    const Address from = tx.sender(hasher);
    const Account current = account(from);
    if (tx.nonce != current.nonce) {
        return ValidationResult::fail("nonce incorrecto: se esperaba " + std::to_string(current.nonce) +
                                      ", llegó " + std::to_string(tx.nonce));
    }
    if (current.balance < tx.amount) {
        return ValidationResult::fail("saldo insuficiente: tiene " + std::to_string(current.balance) +
                                      ", intenta enviar " + std::to_string(tx.amount));
    }
    Account& sender = accounts_[from];
    sender.balance -= tx.amount;
    sender.nonce += 1;
    accounts_[tx.to].balance += tx.amount;
    return ValidationResult::ok();
}

ValidationResult AccountState::applyBlock(const Block& block, std::uint64_t reward,
                                          const Hasher& hasher, const Signer& signer) {
    AccountState next = *this;
    for (std::size_t i = 0; i < block.txs.size(); ++i) {
        const ValidationResult r = next.applyTransaction(block.txs[i], hasher, signer);
        if (!r) {
            return ValidationResult::fail("transacción " + std::to_string(i) + ": " + r.reason());
        }
    }
    next.accounts_[block.miner].balance += reward;
    *this = std::move(next);
    return ValidationResult::ok();
}

}  // namespace minichain
