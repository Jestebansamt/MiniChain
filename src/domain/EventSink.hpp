#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace minichain {

using EventValue = std::variant<std::nullptr_t, bool, std::int64_t, std::string, std::vector<std::string>>;

// Algo que ocurrió y merece contarse. El número de secuencia lo asigna quien lo escribe.
struct Event {
    Event(std::string type, std::optional<std::string> node)
        : type(std::move(type)), node(std::move(node)) {}

    Event& set(std::string key, std::string v) { return put(std::move(key), std::move(v)); }
    Event& set(std::string key, const char* v) { return put(std::move(key), std::string(v)); }
    Event& set(std::string key, std::int64_t v) { return put(std::move(key), v); }
    Event& set(std::string key, std::uint64_t v) { return put(std::move(key), static_cast<std::int64_t>(v)); }
    Event& set(std::string key, int v) { return put(std::move(key), static_cast<std::int64_t>(v)); }
    Event& set(std::string key, bool v) { return put(std::move(key), v); }
    Event& set(std::string key, std::vector<std::string> v) { return put(std::move(key), std::move(v)); }

    std::string type;
    std::optional<std::string> node;
    std::vector<std::pair<std::string, EventValue>> fields;

private:
    Event& put(std::string key, EventValue v) {
        fields.emplace_back(std::move(key), std::move(v));
        return *this;
    }
};

// Puerto: el dominio cuenta lo que pasa emitiendo eventos; nunca imprime.
class EventSink {
public:
    virtual ~EventSink() = default;
    virtual void emit(const Event& event) = 0;
};

}  // namespace minichain
