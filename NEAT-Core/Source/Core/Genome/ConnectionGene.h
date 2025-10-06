#pragma once

#include "Gene.h"

#include <stdexcept>
#include <iostream>
#include <string>

struct ConnectionGene : public Gene {
    int in_node_id;
    int out_node_id;

    float weight;
    bool enabled;

    ConnectionGene(int innovation_num, int fromId, int toId, float initial_weight = 0.0f, bool is_enabled = true)
        : Gene(innovation_num),
        in_node_id(fromId),
        out_node_id(toId),
        weight(initial_weight),
        enabled(is_enabled)
    {

    }

    bool operator==(const ConnectionGene& other) const {
        return in_node_id == other.in_node_id && out_node_id == other.out_node_id;
    }
};

#include <functional>

namespace std {
    /**
     * @brief Specialization of std::hash for ConnectionGene, required by unordered_set.
     * We combine the two node IDs to create a unique hash.
     */
    template <>
    struct hash<ConnectionGene> {
        size_t operator()(const ConnectionGene& conn) const {
            size_t h1 = hash<int>()(conn.in_node_id);
            size_t h2 = hash<int>()(conn.out_node_id);

            return h1 ^ (h2 << 1);
        }
    };
}