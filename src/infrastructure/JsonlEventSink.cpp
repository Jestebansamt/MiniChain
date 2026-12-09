#include "infrastructure/JsonlEventSink.hpp"

#include <cstdio>
#include <stdexcept>
#include <type_traits>

namespace minichain {

namespace {

void writeString(std::ostream& out, const std::string& s) {
    out << '"';
    for (const unsigned char c : s) {
        switch (c) {
            case '"': out << "\\\""; break;
            case '\\': out << "\\\\"; break;
            case '\n': out << "\\n"; break;
            case '\r': out << "\\r"; break;
            case '\t': out << "\\t"; break;
            default:
                if (c < 0x20) {
                    char escaped[8];
                    std::snprintf(escaped, sizeof escaped, "\\u%04x", c);
                    out << escaped;
                } else {
                    out << static_cast<char>(c);  // UTF-8 pasa tal cual
                }
        }
    }
    out << '"';
}

void writeValue(std::ostream& out, const EventValue& value) {
    std::visit(
        [&out](const auto& v) {
            using T = std::decay_t<decltype(v)>;
            if constexpr (std::is_same_v<T, std::nullptr_t>) {
                out << "null";
            } else if constexpr (std::is_same_v<T, bool>) {
                out << (v ? "true" : "false");
            } else if constexpr (std::is_same_v<T, std::int64_t>) {
                out << v;
            } else if constexpr (std::is_same_v<T, std::string>) {
                writeString(out, v);
            } else {
                out << '[';
                for (std::size_t i = 0; i < v.size(); ++i) {
                    if (i > 0) out << ',';
                    writeString(out, v[i]);
                }
                out << ']';
            }
        },
        value);
}

}  // namespace

JsonlEventSink::JsonlEventSink(const std::string& path) : out_(path, std::ios::binary | std::ios::trunc) {
    if (!out_) {
        throw std::runtime_error("no se pudo abrir " + path + " para escribir");
    }
}

void JsonlEventSink::emit(const Event& event) {
    out_ << "{\"seq\":" << ++seq_ << ",\"type\":";
    writeString(out_, event.type);
    out_ << ",\"node\":";
    if (event.node) {
        writeString(out_, *event.node);
    } else {
        out_ << "null";
    }
    for (const auto& [key, value] : event.fields) {
        out_ << ',';
        writeString(out_, key);
        out_ << ':';
        writeValue(out_, value);
    }
    out_ << "}\n";
    out_.flush();
}

}  // namespace minichain
