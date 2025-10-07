#pragma once

#include "Gene.h"

struct NodeGene : public Gene {
    int id;
    enum Type { INPUT, HIDDEN, OUTPUT };
    Type type;
    float x, y;
    float bias;

    enum Activation { SIGMOID, RELU, TANH, LEAKY_RELU, LINEAR, SWISH };
    Activation activation;

    NodeGene(int node_id, Type t, Activation a = SIGMOID, float posX = 0.0f, float posY = 0.0f, float b = 0.0f)
        : Gene(0), id(node_id), type(t), activation(a), x(posX), y(posY), bias(b) {
    }

    NodeGene(int node_id, int innovation_num, Type t, Activation a = SIGMOID, float posX = 0.0f, float posY = 0.0f, float b = 0.0f)
        : Gene(innovation_num), id(node_id), type(t), activation(a), x(posX), y(posY), bias(b) {
    }

    NodeGene() : Gene(0), id(0), type(HIDDEN), activation(SIGMOID), x(0), y(0), bias(0.0f) {
    }

    bool operator==(const NodeGene& other) const {
        return id == other.id;
    }
};

#include <functional>

namespace std {
    /**
     * @brief Specialization of std::hash for NodeGene, required by unordered_set.
     * Hashed based purely on the unique Node ID.
     */
    template <>
    struct hash<NodeGene> {
        size_t operator()(const NodeGene& node) const {
            return hash<int>()(node.id);
        }
    };
}