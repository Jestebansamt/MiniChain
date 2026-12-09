#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace minichain {

using Bytes = std::vector<std::uint8_t>;
using Hash32 = std::array<std::uint8_t, 32>;

std::string toHex(const std::uint8_t* data, std::size_t size);

template <class Container>
std::string toHex(const Container& c) {
    return toHex(c.data(), c.size());
}

// Serialización canónica para todo lo que se hashea o se firma:
// enteros en ancho fijo y big-endian; datos de longitud variable con prefijo
// de longitud (u32 big-endian) + contenido; datos de ancho conocido, tal cual.
class ByteWriter {
public:
    ByteWriter& u32(std::uint32_t v);
    ByteWriter& u64(std::uint64_t v);
    ByteWriter& i64(std::int64_t v) { return u64(static_cast<std::uint64_t>(v)); }

    ByteWriter& fixed(const std::uint8_t* data, std::size_t size);
    template <class Container>
    ByteWriter& fixed(const Container& c) { return fixed(c.data(), c.size()); }

    ByteWriter& var(const Bytes& data);

    const Bytes& bytes() const { return out_; }

private:
    Bytes out_;
};

}  // namespace minichain
