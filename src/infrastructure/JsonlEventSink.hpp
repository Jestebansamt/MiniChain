#pragma once

#include <cstdint>
#include <fstream>
#include <string>

#include "domain/EventSink.hpp"

namespace minichain {

// Un objeto JSON por línea; asigna seq creciente desde 1. Formato en docs/events.md.
class JsonlEventSink final : public EventSink {
public:
    explicit JsonlEventSink(const std::string& path);
    void emit(const Event& event) override;

private:
    std::ofstream out_;
    std::int64_t seq_ = 0;
};

}  // namespace minichain
