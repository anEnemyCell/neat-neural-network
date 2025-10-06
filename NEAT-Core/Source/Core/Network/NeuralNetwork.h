#pragma once

#include "Core/Genome/Genome.h"
#include "Core/Utils/Utils.h"
#include <vector>
#include <map>
#include <unordered_map>
#include <queue>
#include <algorithm>

class NeuralNetwork {
private:
    struct NetworkNode {
        int id;
        NodeGene::Type type;
        NodeGene::Activation activation;
        double value;  // Current activation value
        double bias;   // Node bias (if needed)

        // Incoming connections: source_node_id -> weight
        std::vector<std::pair<int, double>> incoming_connections;

        NetworkNode(int node_id, NodeGene::Type t, NodeGene::Activation a)
            : id(node_id), type(t), activation(a), value(0.0), bias(0.0) {
        }
    };

    std::unordered_map<int, NetworkNode> nodes_;
    std::vector<int> input_node_ids_;
    std::vector<int> output_node_ids_;
    std::vector<int> execution_order_;  // Topological order for forward propagation

public:
    NeuralNetwork() = default;

    /**
     * @brief Builds an executable neural network from a genome
     */
    static NeuralNetwork fromGenome(const Genome& genome);

    /**
     * @brief Performs forward propagation through the network
     * @param inputs Vector of input values (must match input node count)
     * @return Vector of output values
     */
    std::vector<double> evaluate(const std::vector<double>& inputs);

    /**
     * @brief Get the number of input nodes
     */
    size_t getInputCount() const { return input_node_ids_.size(); }

    /**
     * @brief Get the number of output nodes
     */
    size_t getOutputCount() const { return output_node_ids_.size(); }

    /**
     * @brief Reset all node values to zero (for sequential evaluations)
     */
    void reset();

    /**
     * @brief Debug: Print network structure
     */
    void printStructure() const;

private:
    /**
     * @brief Build execution order using topological sort
     */
    void buildExecutionOrder();

    /**
     * @brief Apply activation function to a value
     */
    double applyActivation(double x, NodeGene::Activation activation) const;
};