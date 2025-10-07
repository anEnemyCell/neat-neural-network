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
private:
    // Store node information directly from NodeGene
    std::unordered_map<int, NodeGene> nodes_;  // node_id -> NodeGene
    std::unordered_map<int, double> node_values_;  // node_id -> current activation value
    std::unordered_map<int, std::vector<std::pair<int, double>>> incoming_connections_;  // node_id -> [(source_id, weight)]

    std::vector<int> input_node_ids_;
    std::vector<int> output_node_ids_;
    std::vector<int> execution_order_;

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