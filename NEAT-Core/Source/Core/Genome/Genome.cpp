#include "Genome.h"

#include <iostream>
#include <queue>

float Genome::calculateGeneticDistance(const Genome& other, const NeatConfig& config) const {
    const auto& conns1 = connections_.getData();
    const auto& conns2 = other.connections_.getData();

    size_t i = 0;
    size_t j = 0;

    float disjoint_genes = 0.0f;
    float excess_genes = 0.0f;
    float matching_weight_diff = 0.0f;
    int num_matching = 0;

    // --- 1. Simultaneous Iteration ---
    while (i < conns1.size() || j < conns2.size()) {
        if (i < conns1.size() && j < conns2.size()) {
            // Both genomes have genes to compare
            int inno1 = conns1[i].getInnovationNumber();
            int inno2 = conns2[j].getInnovationNumber();

            if (inno1 == inno2) {
                // MATCHING GENE
                matching_weight_diff += std::abs(conns1[i].weight - conns2[j].weight);
                num_matching++;
                i++;
                j++;
            }
            else if (inno1 < inno2) {
                // DISJOINT GENE (in G1 but not G2)
                disjoint_genes++;
                i++;
            }
            else { // inno2 < inno1
                // DISJOINT GENE (in G2 but not G1)
                disjoint_genes++;
                j++;
            }
        }
        else {
            // --- 2. Excess Genes ---
            // One list is exhausted, the rest of the longer list are EXCESS

            // Remaining genes in G1 (conns1) are Excess
            if (i < conns1.size()) {
                excess_genes++;
                i++;
            }
            // Remaining genes in G2 (conns2) are Excess
            else if (j < conns2.size()) {
                excess_genes++;
                j++;
            }
        }
    }

    // --- 3. Final Calculation ---

    // N is the number of genes in the larger genome (for normalization)
    float N = static_cast<float>(std::max(conns1.size(), conns2.size()));
    if (N < 20.0f) { // If very small, use N=1 to prevent over-normalization
        N = 1.0f;
    }

    float avg_weight_diff = (num_matching == 0) ? 0.0f : matching_weight_diff / num_matching;

    // The NEAT distance formula
    float distance = (config.crossover_excess_coeff * excess_genes / N) +
        (config.crossover_disjoint_coeff * disjoint_genes / N) +
        (config.crossover_weight_diff_coeff * avg_weight_diff);

    return distance;
}

Genome Genome::crossover(const Genome& parent1, const Genome& parent2) {
    // Ensure parent1 is the fitter parent
    if (parent2.getRawFitness() > parent1.getRawFitness()) {
        return crossover(parent2, parent1);
    }

    Genome child;
    const auto& conns1 = parent1.connections_.getData();
    const auto& conns2 = parent2.connections_.getData();

    size_t i = 0, j = 0;

    while (i < conns1.size() && j < conns2.size()) {
        int inno1 = conns1[i].getInnovationNumber();
        int inno2 = conns2[j].getInnovationNumber();

        if (inno1 == inno2) {
            // Matching gene: randomly choose from either parent
            if (NeatUtils::randomBool(0.5)) {
                child.connections_.add_sorted(conns1[i]);
            }
            else {
                child.connections_.add_sorted(conns2[j]);
            }
            i++; j++;
        }
        else if (inno1 < inno2) {
            // Disjoint gene from fitter parent
            child.connections_.add_sorted(conns1[i]);
            i++;
        }
        else {
            // Disjoint gene from less fit parent - skip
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
        mutateWeights(config.mutation_weight_perturb_strength);
    }
    if (config.mutation_add_node_chance > NeatUtils::randomDouble(0.0, 1.0)) {
        mutateAddNode(tracker, next_node_id);
    }
    if (config.mutation_add_connection_chance > NeatUtils::randomDouble(0.0, 1.0)) {
        mutateAddConnection(tracker);
    }
    if (config.mutation_link_toggle_chance > NeatUtils::randomDouble(0.0, 1.0)) {
        mutateLinkToggle();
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

void Genome::mutateWeights(float strength) {
    if (connections_.size() == 0) {
        std::cout << "MUTATION: Cannot mutate weights - no connections" << std::endl;
        return;
    }

    ConnectionGene& conn = connections_.random_element();

    // NEAT-style: 90% chance to perturb, 10% chance to assign new weight
    if (NeatUtils::randomBool(0.9)) {
        // Perturb with Gaussian noise scaled by strength
        double delta = NeatUtils::randomGaussian(0.0, strength);
        conn.weight += delta;
    }
    else {
        // Replace with new random weight in [-1, 1]
        conn.weight = NeatUtils::randomDouble(-1.0, 1.0);
    }

    // Clamp to keep weights bounded
    conn.weight = NeatUtils::clamp(conn.weight, -5.0f, 5.0f);
}

void Genome::mutateAddConnection(InnovationTracker& tracker) {
    if (nodes_.size() < 2) return;

    std::vector<NodeGene> node_list = nodes_.getData();
    
    for (size_t attempts = 0; attempts < 200; attempts++) { // More attempts
        // Get two random distinct nodes
        int idx1 = NeatUtils::randomInt(0, node_list.size() - 1);
        int idx2 = NeatUtils::randomInt(0, node_list.size() - 1);
        if (idx1 == idx2) continue;

        const NodeGene& node1 = node_list[idx1];
        const NodeGene& node2 = node_list[idx2];
        
        // More permissive: allow connections if nodes are in different layers
        // Don't require strict x ordering for all cases
        if (node1.x == node2.x) {
            // Same layer - only allow if one is input and one is output (shouldn't happen but safety)
            continue;
        }
        
        // Determine source and target based on layer position
        int from_id, to_id;
        if (node1.x < node2.x) {
            from_id = node1.id;
            to_id = node2.id;
        } else {
            from_id = node2.id;
            to_id = node1.id;
        }

        // Check if connection already exists
        ConnectionGene test_conn(0, from_id, to_id);
        if (connections_.contains(test_conn)) continue;

        // Less strict cycle checking for small networks
        if (connections_.size() < 10) {
            // For very small networks, be more permissive about cycles
            // (they're unlikely to occur in minimal networks)
        } else if (wouldCreateCycle(from_id, to_id)) {
            continue;
        }

        // Create the connection
        int innovation = tracker.get_connection_innovation_num(from_id, to_id);
        ConnectionGene new_conn(innovation, from_id, to_id);
        new_conn.weight = NeatUtils::randomDouble(-2.0, 2.0); // Wider weight range
        
        connections_.add_sorted(new_conn);
        return;
    }
}

void Genome::mutateAddNode(InnovationTracker& tracker, int& next_node_id) {
    if (connections_.size() == 0) {
        std::cout << "MUTATION: Cannot add node - no connections to split" << std::endl;
        return;
    }

    ConnectionGene& conn = connections_.random_element();

    // Use find_by_id instead of direct indexing
    NodeGene* in_node_ptr = nodes_.find_by_id(conn.in_node_id);
    NodeGene* out_node_ptr = nodes_.find_by_id(conn.out_node_id);

    if (!in_node_ptr || !out_node_ptr) {
        std::cout << "MUTATION: Cannot find nodes for connection "
            << conn.in_node_id << " -> " << conn.out_node_id << std::endl;
        return;
    }

    NodeGene& in_node = *in_node_ptr;
    NodeGene& out_node = *out_node_ptr;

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

void Genome::mutateLinkToggle() {
    if (connections_.size() == 0) return;

    ConnectionGene& conn = connections_.random_element();

    if (conn.enabled) {
        // Disable with high probability (e.g. 95%)
        if (NeatUtils::randomBool(0.95)) {
            conn.enabled = false;
        }
    }
    else {
        // Enable with lower probability (e.g. 25%)
        if (NeatUtils::randomBool(0.25)) {
            conn.enabled = true;
        }
    }
}

bool Genome::wouldCreateCycle(int from_node_id, int to_node_id) const {
    // Simple check: if there's already a path from to_node_id to from_node_id, it would create a cycle
    std::unordered_set<int> visited;
    std::queue<int> queue;

    queue.push(to_node_id);
    visited.insert(to_node_id);

    while (!queue.empty()) {
        int current = queue.front();
        queue.pop();

        // Check all outgoing connections from current node
        for (const auto& conn : connections_.getData()) {
            if (conn.in_node_id == current && conn.enabled) {
                if (conn.out_node_id == from_node_id) {
                    return true; // Cycle detected!
                }
                if (visited.find(conn.out_node_id) == visited.end()) {
                    visited.insert(conn.out_node_id);
                    queue.push(conn.out_node_id);
                }
            }
        }
    }

    return false;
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
        }

        os << node.id << "\t" << type_str << "\t\t" << activation_str
            << "\t" << node.x << "\t" << node.y << "\t" << node.getInnovationNumber() << std::endl;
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