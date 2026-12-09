#pragma once

#include <vector>

#include "application/Node.hpp"
#include "domain/Block.hpp"
#include "domain/EventSink.hpp"

namespace minichain {

// Simulación de red: todos los nodos viven en el mismo proceso.
// Difundir = entregar el bloque a cada uno de los demás, que validan por su cuenta.
class Network {
public:
    explicit Network(EventSink& sink) : sink_(sink) {}

    void add(Node& node) { nodes_.push_back(&node); }
    void broadcast(const Node& from, const Block& block);

private:
    EventSink& sink_;
    std::vector<Node*> nodes_;
};

}  // namespace minichain
