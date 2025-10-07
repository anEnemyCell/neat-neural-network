#pragma once

/**
 * @brief Configuration structure for NEAT algorithm parameters.
 *
 * Pass an instance of this struct to the NEAT constructor to customize
 * the evolutionary algorithm behavior.
 */
struct NeatConfig {
    // ===== Population & Structure =====
    int population_size = 150;
    int input_node_count = 2;
    int output_node_count = 1;
    int max_nodes = 1000;           // Maximum nodes per genome
    int max_connections = 3000;     // Maximum connections per genome

    // ===== Network Properties =====
    bool use_bias = true;
    bool recurrent_connections = false;  // Allow cycles (if implemented)
    bool feed_forward_only = true;       // Enforce feed-forward architecture

    // ===== Initialization Ranges =====
    float initial_weight_min = -2.0f;
    float initial_weight_max = 2.0f;
    float initial_bias_min = -1.0f;
    float initial_bias_max = 1.0f;

    // ===== Weight Mutation =====
    float mutation_weight_perturb_chance = 0.8f;
    float mutation_weight_perturb_strength = 1.0f;
    float mutation_weight_replace_chance = 0.1f;  // Chance to replace weight entirely
    float mutation_weight_max_perturb = 2.0f;     // Maximum weight change

    // ===== Bias Mutation =====
    float mutation_bias_perturb_chance = 0.3f;
    float mutation_bias_perturb_strength = 0.5f;
    float mutation_bias_replace_chance = 0.05f;   // Chance to replace bias entirely

    // ===== Structural Mutation =====
    float mutation_add_connection_chance = 0.08f;
    float mutation_add_node_chance = 0.05f;
    float mutation_link_toggle_chance = 0.01f;
    float mutation_remove_node_chance = 0.005f;   // New: remove nodes
    float mutation_remove_connection_chance = 0.005f; // New: remove connections

    // ===== Connection Creation =====
    int max_connection_attempts = 50;             // Attempts to find valid connection
    float connection_reenable_chance = 0.25f;     // Chance to reenable disabled connection

    // ===== Speciation =====
    float species_compatibility_threshold = 2.0f;
    float species_compatibility_mod = 1.0f;       // Dynamic compatibility adjustment
    int min_species_size = 5;                     // Minimum species members
    int max_species_count = 30;                   // Maximum number of species

    // ===== Species Protection =====
    float species_elitism_rate = 0.15f;
    int species_stagnation_generations = 15;
    int species_young_age_threshold = 10;
    float species_young_age_bonus = 1.2f;         // Fitness boost for young species
    float species_old_age_penalty = 0.8f;         // Fitness penalty for old species

    // ===== Crossover =====
    float crossover_disjoint_coeff = 1.0f;
    float crossover_excess_coeff = 1.0f;
    float crossover_weight_diff_coeff = 0.5f;
    float crossover_inherit_disabled_chance = 0.75f; // Chance to inherit disabled gene
    bool crossover_fitness_based = true;          // Select parents based on fitness

    // ===== Selection Pressure =====
    float selection_tournament_size = 0.1f;       // Fraction of population in tournament
    float selection_power = 1.5f;                 // Exponential selection pressure
    bool elitism_global = true;                   // Always keep best genome
    int elitism_count = 1;                        // Number of elites to preserve

    // ===== Node Types & Activation =====
    float mutation_change_activation_chance = 0.02f; // Chance to change node activation
    std::vector<NodeGene::Activation> allowed_activations = {
    NodeGene::TANH,      // Good for [-1, 1] range
    NodeGene::LEAKY_RELU,// Allows negatives
    NodeGene::LINEAR,    // Direct passthrough
    NodeGene::SWISH,     // Smooth, handles negatives
    NodeGene::SIGMOID,   // Keep for compatibility
    NodeGene::RELU
    };

    // ===== Novelty Search (Optional) =====
    bool use_novelty_search = false;
    float novelty_threshold = 6.0f;
    int novelty_k = 15;
    float novelty_weight = 0.5f;                  // Blend with fitness (0=fitness only, 1=novelty only)

    // ===== Clamping Ranges =====
    float weight_clamp_min = -3.0f;
    float weight_clamp_max = 5.0f;
    float bias_clamp_min = -3.0f;
    float bias_clamp_max = 3.0f;

    // ===== Advanced Mutation Controls =====
    float mutation_rate_decay = 0.999f;           // Gradually reduce mutation rates
    float complexity_regulation = 0.001f;         // Penalty for complex genomes
    int stagnation_generations = 100;             // Global stagnation limit

    // ===== Validation =====
    bool validate() const {
        if (population_size <= 0) return false;
        if (input_node_count <= 0 || output_node_count <= 0) return false;
        if (species_compatibility_threshold <= 0) return false;
        if (mutation_rate_decay <= 0 || mutation_rate_decay > 1.0f) return false;

        // Check all probabilities are in [0,1]
        auto checkProb = [](float p) { return p >= 0.0f && p <= 1.0f; };
        if (!checkProb(mutation_weight_perturb_chance)) return false;
        if (!checkProb(mutation_bias_perturb_chance)) return false;
        if (!checkProb(mutation_add_connection_chance)) return false;
        if (!checkProb(mutation_add_node_chance)) return false;
        if (!checkProb(mutation_link_toggle_chance)) return false;
        if (!checkProb(species_elitism_rate)) return false;

        return true;
    }

    // ===== Preset Configurations =====

    static NeatConfig xorConfig() {
        NeatConfig config;
        config.population_size = 250;
        config.input_node_count = 2;
        config.output_node_count = 1;
        config.use_bias = true;

        // Much higher mutation rates for exploration
        config.mutation_weight_perturb_chance = 0.95f;
        config.mutation_weight_perturb_strength = 2.0f;
        config.mutation_add_connection_chance = 0.4f;  // 4x higher than before
        config.mutation_add_node_chance = 0.2f;
        config.mutation_link_toggle_chance = 0.1f;

        // More lenient speciation to protect innovation
        config.species_compatibility_threshold = 4.0f;  // Higher = more species
        config.species_elitism_rate = 0.15f;
        config.species_stagnation_generations = 25;  // Don't kill species too quickly
        config.species_young_age_threshold = 8;  // Protect young species

        // Wider weight ranges
        config.initial_weight_min = -3.0f;
        config.initial_weight_max = 3.0f;
        config.weight_clamp_min = 2.0f;
        config.weight_clamp_max = 2.0f;

        // Crossover settings
        config.crossover_disjoint_coeff = 1.0f;
        config.crossover_excess_coeff = 1.0f;
        config.crossover_weight_diff_coeff = 0.4f;  // Lower weight difference coefficient

        return config;
    }
    static NeatConfig fastExploration() {
        NeatConfig config;
        config.population_size = 100;
        config.mutation_weight_perturb_chance = 0.9f;
        config.mutation_add_connection_chance = 0.15f;
        config.mutation_add_node_chance = 0.08f;
        config.species_compatibility_threshold = 3.0f;
        config.species_stagnation_generations = 10;
        return config;
    }

    static NeatConfig conservative() {
        NeatConfig config;
        config.population_size = 200;
        config.mutation_weight_perturb_chance = 0.6f;
        config.mutation_add_connection_chance = 0.05f;
        config.mutation_add_node_chance = 0.02f;
        config.species_compatibility_threshold = 1.5f;
        config.species_stagnation_generations = 20;
        return config;
    }

    static NeatConfig complexProblems() {
        NeatConfig config;
        config.population_size = 300;
        config.max_nodes = 5000;
        config.max_connections = 10000;
        config.mutation_add_connection_chance = 0.1f;
        config.mutation_add_node_chance = 0.03f;
        config.species_compatibility_threshold = 4.0f;
        config.complexity_regulation = 0.0001f;  // Lower penalty for complex problems
        return config;
    }

    void print() const {
        printf("=== NEAT Configuration ===\n");
        printf("Population: %d genomes\n", population_size);
        printf("Network: %d inputs, %d outputs, bias: %s\n",
            input_node_count, output_node_count, use_bias ? "yes" : "no");
        printf("Mutation chances: weight=%.2f, bias=%.2f, conn=%.2f, node=%.2f\n",
            mutation_weight_perturb_chance, mutation_bias_perturb_chance,
            mutation_add_connection_chance, mutation_add_node_chance);
        printf("Speciation: threshold=%.1f, elitism=%.1f%%, stagnation=%d gens\n",
            species_compatibility_threshold, species_elitism_rate * 100.0f,
            species_stagnation_generations);
        printf("Limits: %d max nodes, %d max connections\n", max_nodes, max_connections);
    }
};