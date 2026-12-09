#include "domain/Bytes.hpp"

namespace minichain {

std::string toHex(const std::uint8_t* data, std::size_t size) {
    static constexpr char kDigits[] = "0123456789abcdef";
    std::string out;
    out.reserve(size * 2);
    for (std::size_t i = 0; i < size; ++i) {
        out.push_back(kDigits[data[i] >> 4]);
        out.push_back(kDigits[data[i] & 0x0F]);
    }
    return out;
}

ByteWriter& ByteWriter::u32(std::uint32_t v) {
    for (int shift = 24; shift >= 0; shift -= 8) {
        out_.push_back(static_cast<std::uint8_t>(v >> shift));
    }
    return *this;
}

ByteWriter& ByteWriter::u64(std::uint64_t v) {
    for (int shift = 56; shift >= 0; shift -= 8) {
        out_.push_back(static_cast<std::uint8_t>(v >> shift));
    }
    return *this;
}

ByteWriter& ByteWriter::fixed(const std::uint8_t* data, std::size_t size) {
    out_.insert(out_.end(), data, data + size);
    return *this;
}

ByteWriter& ByteWriter::var(const Bytes& data) {
    u32(static_cast<std::uint32_t>(data.size()));
    return fixed(data.data(), data.size());
}

}  // namespace minichain
