#include "NeuralNetwork.h"

#include <iostream>
#include <cmath>

NeuralNetwork NeuralNetwork::fromGenome(const Genome& genome) {
    NeuralNetwork network;

    // 1. Copy nodes and initialize values
    for (const auto& node_gene : genome.getNodes().getData()) {
        network.nodes_[node_gene.id] = node_gene;
        network.node_values_[node_gene.id] = 0.0;

        if (node_gene.type == NodeGene::INPUT) {
            network.input_node_ids_.push_back(node_gene.id);
        }
        else if (node_gene.type == NodeGene::OUTPUT) {
            network.output_node_ids_.push_back(node_gene.id);
        }
    }

    // 2. Build connection map
    for (const auto& conn_gene : genome.getConnections().getData()) {
        if (conn_gene.enabled) {
            network.incoming_connections_[conn_gene.out_node_id].emplace_back(
                conn_gene.in_node_id, conn_gene.weight
            );
        }
    }

    // 3. Build execution order
    network.buildExecutionOrder();
    return network;
}

void NeuralNetwork::buildExecutionOrder() {
    execution_order_.clear();

    std::vector<std::pair<float, int>> node_order;
    for (const auto& [node_id, node] : nodes_) {
        node_order.emplace_back(node.x, node_id);
    }

    std::sort(node_order.begin(), node_order.end());
    execution_order_.reserve(node_order.size());
    for (const auto& [x, node_id] : node_order) {
        execution_order_.push_back(node_id);
    }
}

std::vector<double> NeuralNetwork::evaluate(const std::vector<double>& inputs) {
    if (inputs.size() != input_node_ids_.size()) {
        throw std::invalid_argument("Input size doesn't match network input count");
    }

    reset();

    // 1. Set input values
    for (size_t i = 0; i < input_node_ids_.size(); i++) {
        node_values_[input_node_ids_[i]] = inputs[i];
    }

    // 2. Propagate through network
    for (int node_id : execution_order_) {
        const auto& node = nodes_[node_id];
        if (node.type == NodeGene::INPUT) continue;

        double sum = 0.0;
        if (incoming_connections_.count(node_id)) {
            for (const auto& [source_id, weight] : incoming_connections_.at(node_id)) {
                sum += node_values_[source_id] * weight;
            }
        }

        sum += nodes_[node_id].bias;

        node_values_[node_id] = applyActivation(sum, node.activation);
    }

    // 3. Collect outputs
    std::vector<double> outputs;
    for (int output_id : output_node_ids_) {
        outputs.push_back(node_values_[output_id]);
    }
    return outputs;
}

double NeuralNetwork::applyActivation(double x, NodeGene::Activation activation) const {
    switch (activation) {
    case NodeGene::SIGMOID:
        return 1.0 / (1.0 + std::exp(-x)); // [0, 1]

    case NodeGene::RELU:
        return std::max(0.0, x); // [0, inf)

    case NodeGene::TANH:
        return std::tanh(x); // [-1, 1]

    case NodeGene::LEAKY_RELU:
        return (x > 0.0) ? x : 0.01 * x; // (-inf, inf) - allows small negatives

    case NodeGene::LINEAR:
        return x; // (-inf, inf) - direct passthrough

    case NodeGene::SWISH:
        return x / (1.0 + std::exp(-x)); // (-inf, inf) - smooth, handles negatives

    default:
        return std::tanh(x);
    }
}

void NeuralNetwork::reset() {
    for (auto& [node_id, value] : node_values_) {
        value = 0.0;
    }
}