#include "Genome.h"

#include <iostream>
#include <queue>
#include <unordered_set>
#include <algorithm>
#include <cmath>
#include "Core/Utils/Utils.h"

float Genome::calculateGeneticDistance(const Genome& other, const NeatConfig& config) const {
    const auto& conns1 = connections_.getData();
    const auto& conns2 = other.connections_.getData();

    size_t i = 0, j = 0;
    float disjoint_genes = 0.0f;
    float matching_weight_diff = 0.0f;
    int num_matching = 0;

    while (i < conns1.size() && j < conns2.size()) {
        int inno1 = conns1[i].getInnovationNumber();
        int inno2 = conns2[j].getInnovationNumber();

        if (inno1 == inno2) {
            matching_weight_diff += std::abs(conns1[i].weight - conns2[j].weight);
            num_matching++;
            i++; j++;
        }
        else if (inno1 < inno2) {
            disjoint_genes++; i++;
        }
        else {
            disjoint_genes++; j++;
        }
    }

    float excess_genes = (conns1.size() - i) + (conns2.size() - j);
    float N = std::max({ conns1.size(), conns2.size() });

    excess_genes /= N;
    disjoint_genes /= N;

    float avg_weight_diff = (num_matching == 0) ? 0.0f : matching_weight_diff / num_matching;

    return (config.crossover_excess_coeff * excess_genes) +
        (config.crossover_disjoint_coeff * disjoint_genes) +
        (config.crossover_weight_diff_coeff * avg_weight_diff);
}

Genome Genome::crossover(const Genome& parent1, const Genome& parent2, const NeatConfig& config) {
    // Ensure parent1 is the fitter parent
    if (parent2.getRawFitness() > parent1.getRawFitness()) {
        return crossover(parent2, parent1, config);
    }

    Genome child;
    const auto& conns1 = parent1.connections_.getData();
    const auto& conns2 = parent2.connections_.getData();

    size_t i = 0, j = 0;

    while (i < conns1.size() && j < conns2.size()) {
        int inno1 = conns1[i].getInnovationNumber();
        int inno2 = conns2[j].getInnovationNumber();

        if (inno1 == inno2) {
            // Matching gene
            const ConnectionGene& chosen = NeatUtils::randomBool(0.5) ? conns1[i] : conns2[j];

            // Handle disabled genes
            if (!chosen.enabled && NeatUtils::randomBool(config.crossover_inherit_disabled_chance)) {
                // Skip disabled gene based on chance
                i++; j++;
                continue;
            }

            child.connections_.add_sorted(chosen);
            i++; j++;
        }
        else if (inno1 < inno2) {
            // Disjoint from fitter parent - always include
            if (NeatUtils::randomBool(0.7f)) { // 70% chance to include
                child.connections_.add_sorted(conns1[i]);
            }
            i++;
        }
        else {
            // Disjoint from less fit parent - skip
            j++;
        }
    }

    // Add remaining genes from fitter parent
    while (i < conns1.size()) {
        child.connections_.add_sorted(conns1[i]);
        i++;
    }

    // Copy nodes from fitter parent
    child.nodes_ = parent1.nodes_;

    return child;
}

void Genome::mutate(InnovationTracker& tracker, int& next_node_id, const NeatConfig& config) {
    if (config.mutation_weight_perturb_chance > NeatUtils::randomDouble(0.0, 1.0)) {
        mutateWeights(config);
    }
    if (config.use_bias && config.mutation_bias_perturb_chance > NeatUtils::randomDouble(0.0, 1.0)) {
        mutateBias(config);
    }
    if (config.mutation_add_node_chance > NeatUtils::randomDouble(0.0, 1.0)) {
        mutateAddNode(tracker, next_node_id, config);
    }
    if (config.mutation_add_connection_chance > NeatUtils::randomDouble(0.0, 1.0)) {
        mutateAddConnection(tracker, config);
    }
    if (config.mutation_link_toggle_chance > NeatUtils::randomDouble(0.0, 1.0)) {
        mutateLinkToggle(config);
    }
    if (config.mutation_remove_node_chance > NeatUtils::randomDouble(0.0, 1.0)) {
        mutateRemoveNode();
    }
    if (config.mutation_remove_connection_chance > NeatUtils::randomDouble(0.0, 1.0)) {
        mutateRemoveConnection();
    }
    if (config.mutation_change_activation_chance > NeatUtils::randomDouble(0.0, 1.0)) {
        mutateActivationFunction(config);
    }
}

int Genome::getHighestNodeId() const {
    int max_id = 0;

    if (nodes_.size() == 0) {
        return 0;
    }

    const std::vector<NodeGene>& node_data = nodes_.getData();

    for (const auto& node : node_data) {
        if (node.id > max_id) {
            max_id = node.id;
        }
    }

    return max_id;
}

void Genome::mutateWeights(const NeatConfig& config) {
    if (connections_.size() == 0) return;

    ConnectionGene& conn = connections_.random_element();

    if (NeatUtils::randomBool(1.0f - config.mutation_weight_replace_chance)) {
        double delta = NeatUtils::randomGaussian(0.0, config.mutation_weight_perturb_strength);
        delta = NeatUtils::clamp(
            delta,
            static_cast<double>(-config.mutation_weight_max_perturb),
            static_cast<double>(config.mutation_weight_max_perturb)
        );
        conn.weight += delta;
    }
    else {
        conn.weight = NeatUtils::randomDouble(-1.0, 1.0);
    }

    conn.weight = NeatUtils::clamp(conn.weight, config.weight_clamp_min, config.weight_clamp_max);
}

void Genome::mutateBias(const NeatConfig& config) {
    if (nodes_.size() == 0) {
        return;
    }

    NodeGene& node = nodes_.random_element();

    if (node.type == NodeGene::INPUT) {
        return;
    }

    if (NeatUtils::randomBool(1.0f - config.mutation_bias_replace_chance)) {
        double delta = NeatUtils::randomGaussian(0.0, config.mutation_bias_perturb_strength);
        node.bias += delta;
    }
    else {
        node.bias = NeatUtils::randomDouble(config.initial_bias_min, config.initial_bias_max);
    }

    node.bias = NeatUtils::clamp(node.bias, config.bias_clamp_min, config.bias_clamp_max);
}

void Genome::mutateAddConnection(InnovationTracker& tracker, const NeatConfig& config) {
    if (nodes_.size() < 2 || wouldExceedConnectionLimit(config)) return;

    const auto& node_list = nodes_.getData();

    // Try to find valid node pairs more efficiently
    std::vector<int> candidate_indices;
    for (size_t i = 0; i < node_list.size(); i++) {
        candidate_indices.push_back(i);
    }

    std::shuffle(candidate_indices.begin(), candidate_indices.end(), NeatUtils::rng);

    int attempts = 0;
    for (size_t i = 0; i < candidate_indices.size() && attempts < config.max_connection_attempts; i++) {
        for (size_t j = i + 1; j < candidate_indices.size() && attempts < config.max_connection_attempts; j++) {
            attempts++;

            const auto& node1 = node_list[candidate_indices[i]];
            const auto& node2 = node_list[candidate_indices[j]];

            if (node1.x >= node2.x) continue;

            ConnectionGene test_conn(0, node1.id, node2.id);
            if (!connections_.contains(test_conn)) {
                int innovation = tracker.get_connection_innovation_num(node1.id, node2.id);
                ConnectionGene new_conn(innovation, node1.id, node2.id,
                    NeatUtils::randomDouble(config.initial_weight_min, config.initial_weight_max));
                connections_.add_sorted(new_conn);
                return;
            }
        }
    }
}

void Genome::mutateAddNode(InnovationTracker& tracker, int& next_node_id, const NeatConfig& config) {
    if (connections_.size() == 0 || wouldExceedNodeLimit(config)) {
        return;
    }

    ConnectionGene& conn = connections_.random_element();

    NodeGene* in_node_ptr = nodes_.find_by_id(conn.in_node_id);
    NodeGene* out_node_ptr = nodes_.find_by_id(conn.out_node_id);

    if (!in_node_ptr || !out_node_ptr) {
        std::cout << "MUTATION: Cannot find nodes for connection "
            << conn.in_node_id << " -> " << conn.out_node_id << std::endl;
        return;
    }

    NodeGene& in_node = *in_node_ptr;
    NodeGene& out_node = *out_node_ptr;

    // Ensure unique node ID
    while (nodes_.find_by_id(next_node_id) != nullptr) {
        next_node_id++;
    }
    NodeGene middle(next_node_id, NodeGene::HIDDEN, NodeGene::SIGMOID, 0, 0);
    middle.x = (in_node.x + out_node.x) / 2.0f;
    middle.y = (in_node.y + out_node.y) / 2.0f + NeatUtils::randomDouble(-0.05, 0.05);

    middle.setInnovationNumber(tracker.get_new_node_innovation_num());

    ConnectionGene con1(tracker.get_connection_innovation_num(in_node.id, middle.id),
        in_node.id, middle.id, 1.0f);
    ConnectionGene con2(tracker.get_connection_innovation_num(middle.id, out_node.id),
        middle.id, out_node.id, conn.weight);

    connections_.remove(conn);
    connections_.add_sorted(con1);
    connections_.add_sorted(con2);

    nodes_.add(middle);
    next_node_id++;
}

void Genome::mutateLinkToggle(const NeatConfig& config) {
    if (connections_.size() == 0) return;

    ConnectionGene& conn = connections_.random_element();

    if (conn.enabled) {
        // Disable with high probability
        if (NeatUtils::randomBool(0.95)) {
            conn.enabled = false;
        }
    }
    else {
        // Enable with configurable probability
        if (NeatUtils::randomBool(config.connection_reenable_chance)) {
            conn.enabled = true;
        }
    }
}

void Genome::mutateRemoveNode() {
    // Count input and output nodes dynamically
    int input_count = 0, output_count = 0;
    for (const auto& node : nodes_.getData()) {
        if (node.type == NodeGene::INPUT) input_count++;
        else if (node.type == NodeGene::OUTPUT) output_count++;
    }

    // Don't remove if only input/output nodes left
    if (nodes_.size() <= (input_count + output_count)) {
        return;
    }

    // Find hidden nodes only
    std::vector<const NodeGene*> hidden_nodes;
    for (auto& node : nodes_.getData()) {
        if (node.type == NodeGene::HIDDEN) {
            hidden_nodes.push_back(&node);
        }
    }

    if (hidden_nodes.empty()) return;

    // Remove random hidden node
    int idx = NeatUtils::randomInt(0, hidden_nodes.size() - 1);
    int node_id = hidden_nodes[idx]->id;

    // Remove all connections to/from this node
    std::vector<ConnectionGene> to_remove;
    for (const auto& conn : connections_.getData()) {
        if (conn.in_node_id == node_id || conn.out_node_id == node_id) {
            to_remove.push_back(conn);
        }
    }

    for (const auto& conn : to_remove) {
        connections_.remove(conn);
    }

    // Remove the node
    nodes_.remove(*hidden_nodes[idx]);
}

void Genome::mutateRemoveConnection() {
    if (connections_.size() <= 1) return;

    ConnectionGene& conn = connections_.random_element();
    connections_.remove(conn);
}

void Genome::mutateActivationFunction(const NeatConfig& config) {
    if (nodes_.size() == 0) return;

    NodeGene& node = nodes_.random_element();

    // Don't change activation of input nodes
    if (node.type == NodeGene::INPUT) return;

    std::vector<NodeGene::Activation> available_activations = config.allowed_activations;

    // Remove current activation if it's in the list
    auto it = std::find(available_activations.begin(), available_activations.end(), node.activation);
    if (it != available_activations.end()) {
        available_activations.erase(it);
    }

    if (!available_activations.empty()) {
        int new_idx = NeatUtils::randomInt(0, available_activations.size() - 1);
        node.activation = available_activations[new_idx];
    }
}

void Genome::print(std::ostream& os) const {
    os << "=== GENOME STRUCTURE ===" << std::endl;
    os << "Fitness: " << raw_fitness_ << " (adjusted: " << adjusted_fitness_ << ")" << std::endl;
    os << "Species: " << species_id_ << std::endl;

    // Print nodes
    os << "\nNODES (" << nodes_.size() << " total):" << std::endl;
    os << "ID\tType\t\tActivation\tX\tY\tInnovation" << std::endl;
    os << "------------------------------------------------------------------------" << std::endl;

    for (const auto& node : nodes_.getData()) {
        std::string type_str;
        switch (node.type) {
        case NodeGene::INPUT: type_str = "INPUT"; break;
        case NodeGene::HIDDEN: type_str = "HIDDEN"; break;
        case NodeGene::OUTPUT: type_str = "OUTPUT"; break;
        }

        std::string activation_str;
        switch (node.activation) {
        case NodeGene::SIGMOID: activation_str = "SIGMOID"; break;
        case NodeGene::RELU: activation_str = "RELU"; break;
        case NodeGene::TANH: activation_str = "TANH"; break;
        case NodeGene::LEAKY_RELU: activation_str = "LEAKY_RELU"; break;
        case NodeGene::LINEAR: activation_str = "LINEAR"; break;
        case NodeGene::SWISH: activation_str = "SWISH"; break;
        }

        os << node.id << "\t" << type_str << "\t\t" << activation_str
            << "\t\t" << std::fixed << std::setprecision(3) << node.x
            << "\t" << std::fixed << std::setprecision(3) << node.y
            << "\t" << node.getInnovationNumber() << std::endl;
    }

    // Print connections
    os << "\nCONNECTIONS (" << connections_.size() << " total):" << std::endl;
    os << "From\tTo\tWeight\tEnabled\tInnovation" << std::endl;
    os << "------------------------------------------------------------------------" << std::endl;

    for (const auto& conn : connections_.getData()) {
        os << conn.in_node_id << "\t" << conn.out_node_id << "\t"
            << std::fixed << std::setprecision(3) << conn.weight << "\t"
            << (conn.enabled ? "YES" : "NO") << "\t"
            << conn.getInnovationNumber() << std::endl;
    }

    // Print network analysis
    os << "\nNETWORK ANALYSIS:" << std::endl;
    int input_count = 0, hidden_count = 0, output_count = 0;
    int enabled_connections = 0, disabled_connections = 0;

    for (const auto& node : nodes_.getData()) {
        switch (node.type) {
        case NodeGene::INPUT: input_count++; break;
        case NodeGene::HIDDEN: hidden_count++; break;
        case NodeGene::OUTPUT: output_count++; break;
        }
    }

    for (const auto& conn : connections_.getData()) {
        if (conn.enabled) enabled_connections++;
        else disabled_connections++;
    }

    os << "Inputs: " << input_count << ", Hidden: " << hidden_count
        << ", Outputs: " << output_count << std::endl;
    os << "Connections: " << enabled_connections << " enabled, "
        << disabled_connections << " disabled" << std::endl;
}

void Genome::printSummary(std::ostream& os) const {
    int inputs = 0, hidden = 0, outputs = 0;
    int enabled = 0, disabled = 0;

    for (const auto& node : nodes_.getData()) {
        switch (node.type) {
        case NodeGene::INPUT: inputs++; break;
        case NodeGene::HIDDEN: hidden++; break;
        case NodeGene::OUTPUT: outputs++; break;
        }
    }

    for (const auto& conn : connections_.getData()) {
        if (conn.enabled) enabled++;
        else disabled++;
    }

    os << "Genome[Fit=" << raw_fitness_ << ", Nodes=" << nodes_.size()
        << " (I:" << inputs << " H:" << hidden << " O:" << outputs << ")"
        << ", Conns=" << connections_.size() << " (E:" << enabled << " D:" << disabled << ")]";
}