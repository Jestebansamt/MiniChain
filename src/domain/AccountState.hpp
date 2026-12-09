#pragma once

#include <cstdint>
#include <map>
#include <vector>

#include "domain/Address.hpp"
#include "domain/Block.hpp"
#include "domain/Genesis.hpp"
#include "domain/Hasher.hpp"
#include "domain/Signer.hpp"
#include "domain/Transaction.hpp"
#include "domain/ValidationResult.hpp"

namespace minichain {

struct Account {
    std::uint64_t balance = 0;
    std::uint64_t nonce = 0;  // próxima transacción esperada de esta cuenta
};

class AccountState {
public:
    static AccountState fromGenesis(const std::vector<Allocation>& allocations);

    const Account& account(const Address& address) const;
    const std::map<Address, Account>& accounts() const { return accounts_; }

    // Comprueba firma, nonce y saldo; solo modifica el estado si todo es correcto.
    ValidationResult applyTransaction(const Transaction& tx, const Hasher& hasher, const Signer& signer);

    // Todo o nada: aplica las transacciones en orden y acredita la recompensa al minero.
    ValidationResult applyBlock(const Block& block, std::uint64_t reward,
                                const Hasher& hasher, const Signer& signer);

private:
    std::map<Address, Account> accounts_;
};

}  // namespace minichain
