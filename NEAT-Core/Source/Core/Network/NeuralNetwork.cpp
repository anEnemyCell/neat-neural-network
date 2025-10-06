#include "NeuralNetwork.h"

#include <iostream>

NeuralNetwork NeuralNetwork::fromGenome(const Genome& genome) {
    NeuralNetwork network;

    // 1. Create nodes
    for (const auto& node_gene : genome.getNodes().getData()) {
        network.nodes_.emplace(node_gene.id, NetworkNode(node_gene.id, node_gene.type, node_gene.activation));
        if (node_gene.type == NodeGene::INPUT) {
            network.input_node_ids_.push_back(node_gene.id);
        }
        else if (node_gene.type == NodeGene::OUTPUT) {
            network.output_node_ids_.push_back(node_gene.id);
        }
    }

    std::sort(network.input_node_ids_.begin(), network.input_node_ids_.end());
    std::sort(network.output_node_ids_.begin(), network.output_node_ids_.end());

    // 2. Add connections (assumed valid and enabled)
    for (const auto& conn_gene : genome.getConnections().getData()) {
        network.nodes_.at(conn_gene.out_node_id).incoming_connections.emplace_back(
            conn_gene.in_node_id, conn_gene.weight
        );
    }

    // 3. Build execution order
    network.buildExecutionOrder();

    return network;
}

void NeuralNetwork::buildExecutionOrder() {
    execution_order_.clear();

    std::unordered_map<int, int> in_degree;
    std::unordered_map<int, std::vector<int>> outgoing_edges;
    std::queue<int> queue;

    for (const auto& [node_id, node] : nodes_) {
        in_degree[node_id] = 0;
    }

    for (const auto& [target_id, node] : nodes_) {
        for (const auto& conn : node.incoming_connections) {
            outgoing_edges[conn.first].push_back(target_id);
            in_degree[target_id]++;
        }
    }

    for (const auto& [node_id, _] : nodes_) {
        if (in_degree[node_id] == 0) {
            queue.push(node_id);
        }
    }

    while (!queue.empty()) {
        int current_id = queue.front();
        queue.pop();
        execution_order_.push_back(current_id);

        for (int target_id : outgoing_edges[current_id]) {
            if (--in_degree[target_id] == 0) {
                queue.push(target_id);
            }
        }
    }

    // No cycle check needed for feedforward-only networks
}

std::vector<double> NeuralNetwork::evaluate(const std::vector<double>& inputs) {
    if (inputs.size() != input_node_ids_.size()) {
        throw std::invalid_argument("Input size doesn't match network input count");
    }

    reset();

    // 1. Set input values
    for (size_t i = 0; i < input_node_ids_.size(); i++) {
        nodes_.at(input_node_ids_[i]).value = inputs[i];
    }

    // 2. Propagate through network in topological order
    for (int node_id : execution_order_) {
        auto& node = nodes_.at(node_id);

        // Skip input nodes (already set)
        if (node.type == NodeGene::INPUT) continue;

        double sum = 0.0;

        // Sum all incoming connections
        for (const auto& conn : node.incoming_connections) {
            const auto& source_node = nodes_.at(conn.first);
            sum += source_node.value * conn.second;
        }

        // Add bias (if using bias nodes)
        // sum += node.bias;

        // Apply activation function
        node.value = applyActivation(sum, node.activation);
    }

    // 3. Collect output values
    std::vector<double> outputs;
    outputs.reserve(output_node_ids_.size());
    for (int output_id : output_node_ids_) {
        outputs.push_back(nodes_.at(output_id).value);
    }

    return outputs;
}

double NeuralNetwork::applyActivation(double x, NodeGene::Activation activation) const {
    switch (activation) {
    case NodeGene::SIGMOID:
        return 1.0 / (1.0 + std::exp(-x));

    case NodeGene::RELU:
        return std::max(0.0, x);

    case NodeGene::TANH:
        return std::tanh(x);

    default:
        return 1.0 / (1.0 + std::exp(-x)); // Default to sigmoid
    }
}

void NeuralNetwork::reset() {
    for (auto& pair : nodes_) {
        pair.second.value = 0.0;
    }
}

void NeuralNetwork::printStructure() const {
    std::cout << "Neural Network Structure:" << std::endl;
    std::cout << "Inputs: " << input_node_ids_.size() << ", Outputs: " << output_node_ids_.size()
        << ", Total Nodes: " << nodes_.size() << std::endl;

    std::cout << "Execution Order: ";
    for (int id : execution_order_) {
        std::cout << id << " ";
    }
    std::cout << std::endl;

    // Count connections
    size_t total_connections = 0;
    for (const auto& pair : nodes_) {
        total_connections += pair.second.incoming_connections.size();
    }
    std::cout << "Total Enabled Connections: " << total_connections << std::endl;
}