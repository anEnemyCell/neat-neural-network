#pragma once

/**
 * @brief Configuration structure for NEAT algorithm parameters.
 *
 * Pass an instance of this struct to the NEAT constructor to customize
 * the evolutionary algorithm behavior.
 */
struct NeatConfig {
    // Population settings
    int population_size = 150;
    int input_node_count = 2;
    int output_node_count = 1;
    bool use_bias_node = false;

    // Mutation rates (0.0 - 1.0)
    float mutation_weight_perturb_chance = 0.8f;
    float mutation_weight_perturb_strength = 1.0f;
    float mutation_add_connection_chance = 0.08f;
    float mutation_add_node_chance = 0.05f;
    float mutation_link_toggle_chance = 0.01f;

    // Speciation settings
    float species_compatibility_threshold = 2.0f;
    float species_elitism_rate = 0.15f;
    int species_stagnation_generations = 15;
    int species_young_age_threshold = 10;

    // Crossover settings
    float crossover_disjoint_coeff = 1.0f;
    float crossover_excess_coeff = 1.0f;
    float crossover_weight_diff_coeff = 0.5f;

    // Weight settings
    float initial_weight_min = -2.0f;
    float initial_weight_max = 2.0f;
    float weight_perturb_range = 0.5f;

    // Default configurations for common problems
    static NeatConfig xorConfig() {
        NeatConfig config;
        config.population_size = 250;
        config.input_node_count = 2;
        config.output_node_count = 1;
        config.use_bias_node = true;  // CRITICAL FOR XOR!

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
        config.weight_perturb_range = 2.0f;

        // Crossover settings
        config.crossover_disjoint_coeff = 1.0f;
        config.crossover_excess_coeff = 1.0f;
        config.crossover_weight_diff_coeff = 0.4f;  // Lower weight difference coefficient

        return config;
    }

    static NeatConfig classificationConfig(int inputs, int outputs) {
        NeatConfig config;
        config.input_node_count = inputs;
        config.output_node_count = outputs;
        config.use_bias_node = true;
        config.population_size = 300;
        config.mutation_add_connection_chance = 0.1f;
        return config;
    }

    static NeatConfig reinforcementLearningConfig(int inputs, int outputs) {
        NeatConfig config;
        config.input_node_count = inputs;
        config.output_node_count = outputs;
        config.use_bias_node = true;
        config.population_size = 250;
        config.mutation_weight_perturb_chance = 0.9f;
        config.mutation_add_node_chance = 0.03f;
        return config;
    }

    // Validation
    bool validate() const {
        if (population_size <= 0) return false;
        if (input_node_count <= 0) return false;
        if (output_node_count <= 0) return false;
        if (mutation_weight_perturb_chance < 0.0f || mutation_weight_perturb_chance > 1.0f) return false;
        if (species_elitism_rate < 0.0f || species_elitism_rate > 1.0f) return false;
        return true;
    }

    void print() const {
        printf("NEAT Configuration:\n");
        printf("  Population: %d genomes\n", population_size);
        printf("  Network: %d inputs, %d outputs, bias: %s\n",
            input_node_count, output_node_count, use_bias_node ? "yes" : "no");
        printf("  Mutation chances: weight=%.2f, connection=%.2f, node=%.2f\n",
            mutation_weight_perturb_chance, mutation_add_connection_chance, mutation_add_node_chance);
        printf("  Speciation: threshold=%.1f, elitism=%.1f%%\n",
            species_compatibility_threshold, species_elitism_rate * 100.0f);
    }
};