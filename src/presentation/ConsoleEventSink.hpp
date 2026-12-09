#pragma once

#include <map>
#include <string>
#include <vector>

#include "domain/EventSink.hpp"

namespace minichain {

// Narra los eventos en la consola, en español, para seguir la demo sin el visor.
class ConsoleEventSink final : public EventSink {
public:
    void emit(const Event& event) override;

private:
    std::string nameOf(const std::string& address) const;

    std::map<std::string, std::string> names_;
    bool miningLineOpen_ = false;
};

// Reenvía cada evento a varios destinos (archivo JSONL y consola).
class TeeEventSink final : public EventSink {
public:
    explicit TeeEventSink(std::vector<EventSink*> sinks) : sinks_(std::move(sinks)) {}
    void emit(const Event& event) override {
        for (EventSink* sink : sinks_) sink->emit(event);
    }

private:
    std::vector<EventSink*> sinks_;
};

}  // namespace minichain
