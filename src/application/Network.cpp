#include "application/Network.hpp"

#include <string>

namespace minichain {

void Network::broadcast(const Node& from, const Block& block) {
    std::vector<std::string> recipients;
    for (const Node* node : nodes_) {
        if (node != &from) {
            recipients.push_back(node->id());
        }
    }
    sink_.emit(Event("BlockBroadcast", from.id())
                   .set("index", block.index)
                   .set("hash", toHex(block.hash))
                   .set("to", recipients));

    for (Node* node : nodes_) {
        if (node != &from) {
            node->receiveBlock(block, from.id());
        }
    }
}

}  // namespace minichain
