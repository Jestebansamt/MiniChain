#include "presentation/ConsoleEventSink.hpp"

#include <iomanip>
#include <iostream>
#include <string_view>
#include <type_traits>

namespace minichain {

namespace {

const EventValue* find(const Event& e, std::string_view key) {
    for (const auto& [k, v] : e.fields) {
        if (k == key) return &v;
    }
    return nullptr;
}

std::string text(const Event& e, std::string_view key) {
    const EventValue* value = find(e, key);
    if (!value) return {};
    return std::visit(
        [](const auto& v) -> std::string {
            using T = std::decay_t<decltype(v)>;
            if constexpr (std::is_same_v<T, std::nullptr_t>) {
                return "null";
            } else if constexpr (std::is_same_v<T, bool>) {
                return v ? "sí" : "no";
            } else if constexpr (std::is_same_v<T, std::int64_t>) {
                return std::to_string(v);
            } else if constexpr (std::is_same_v<T, std::string>) {
                return v;
            } else {
                std::string joined;
                for (const auto& s : v) joined += (joined.empty() ? "" : ", ") + s;
                return joined;
            }
        },
        *value);
}

std::vector<std::string> list(const Event& e, std::string_view key) {
    const EventValue* value = find(e, key);
    if (const auto* v = value ? std::get_if<std::vector<std::string>>(value) : nullptr) return *v;
    return {};
}

std::string shortHex(const std::string& hex) {
    return hex.size() > 16 ? hex.substr(0, 16) + "…" : hex;
}

}  // namespace

std::string ConsoleEventSink::nameOf(const std::string& address) const {
    const auto it = names_.find(address);
    return it != names_.end() ? it->second : shortHex(address);
}

void ConsoleEventSink::emit(const Event& e) {
    const std::string node = e.node.value_or("red");

    if (e.type == "MiningProgress") {
        std::cout << "\r  " << std::left << std::setw(8) << node << "  minando #" << text(e, "index")
                  << " · nonce " << std::setw(9) << text(e, "nonce") << " · " << shortHex(text(e, "hash"))
                  << " · " << text(e, "zeroBits") << "/" << text(e, "target") << " bits   " << std::flush;
        miningLineOpen_ = true;
        return;
    }
    if (miningLineOpen_) {
        std::cout << '\n';
        miningLineOpen_ = false;
    }

    std::cout << "  " << std::left << std::setw(8) << node << "  ";

    if (e.type == "WalletCreated") {
        names_[text(e, "address")] = text(e, "name");
        std::cout << "wallet " << std::setw(9) << text(e, "name") << " dirección " << text(e, "address");
    } else if (e.type == "GenesisCreated") {
        std::cout << "bloque génesis " << shortHex(text(e, "hash")) << " · saldos:";
        for (const std::string& a : list(e, "allocations")) {
            const auto colon = a.find(':');
            std::cout << ' ' << nameOf(a.substr(0, colon)) << '=' << a.substr(colon + 1);
        }
        std::cout << " · dificultad " << text(e, "difficultyBits") << " bits · recompensa " << text(e, "reward");
    } else if (e.type == "NodeStarted") {
        std::cout << "arranca con el génesis " << shortHex(text(e, "genesisHash"));
    } else if (e.type == "TransactionSubmitted" || e.type == "TransactionRejected") {
        const bool ok = e.type == "TransactionSubmitted";
        std::cout << (ok ? "acepta tx    " : "RECHAZA tx   ") << nameOf(text(e, "from")) << " → "
                  << nameOf(text(e, "to")) << " " << text(e, "amount") << " (nonce " << text(e, "nonce") << ")";
        if (!ok) std::cout << " · " << text(e, "reason");
    } else if (e.type == "BlockMined") {
        const bool rewrite = text(e, "rewrite") == "sí";
        std::cout << (rewrite ? "RE-MINA el bloque #" : "mina el bloque #") << text(e, "index") << " · "
                  << text(e, "attempts") << " intentos en " << text(e, "millis") << " ms · "
                  << shortHex(text(e, "hash"));
    } else if (e.type == "BlockBroadcast") {
        std::cout << "difunde #" << text(e, "index") << " " << shortHex(text(e, "hash")) << " → " << text(e, "to");
    } else if (e.type == "BlockAccepted") {
        std::cout << "acepta #" << text(e, "index") << " de " << text(e, "from");
    } else if (e.type == "BlockRejected") {
        std::cout << "RECHAZA #" << text(e, "index") << " de " << text(e, "from") << " · " << text(e, "reason");
    } else if (e.type == "ChainTampered") {
        std::cout << "MANIPULA el bloque #" << text(e, "index") << ": tx " << text(e, "txIndex") << " "
                  << text(e, "field") << " " << text(e, "oldValue") << " → " << text(e, "newValue");
    } else if (e.type == "ChainValidated") {
        std::cout << "revisa su cadena: " << (text(e, "valid") == "sí" ? "VÁLIDA" : "INVÁLIDA");
        const auto statuses = list(e, "statuses");
        for (std::size_t i = 0; i < statuses.size(); ++i) {
            std::cout << "\n              #" << i << "  " << statuses[i];
        }
    } else {
        std::cout << e.type;
    }
    std::cout << '\n';
}

}  // namespace minichain
