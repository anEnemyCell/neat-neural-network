#include "Population.h"

#include "Core/NeatConfig.h"
#include "Core/Utils/Utils.h"
#include <iostream>


Population::Population() : next_node_id_(0) {
    
}

void Population::initialize(const NeatConfig& config) {
    genomes_.clear();
    species_.clear();
    generation_ = 0;
    best_fitness_ = 0.0f;

	// Reset stagnation counters
    generations_without_improvement_ = 0;
    previous_best_fitness_ = 0.0f;
    current_mutation_rate_ = 1.0f;

    // Reset the innovation tracker to ensure clean state
    tracker_.reset();

    // Start node IDs from 1 and ensure they stay positive
    next_node_id_ = config.input_node_count + config.output_node_count + 1;

    std::cout << "Population init: " << config.population_size << " genomes, next_node_id: " << next_node_id_ << std::endl;

    for (int i = 0; i < config.population_size; i++) {
        Genome genome = createInitialGenome(config);

        // Validate the created genome
        bool valid = true;
        for (const auto& node : genome.getNodes().getData()) {
            if (node.id <= 0) {
                std::cout << "CRITICAL: Genome " << i << " has invalid node ID: " << node.id << std::endl;
                valid = false;
                break;
            }
        }

        if (valid) {
            genomes_.push_back(genome);
        }
        else {
            // Create a fallback genome
            std::cout << "Creating fallback genome for index " << i << std::endl;
            genomes_.push_back(createFallbackGenome(config));
        }
    }

    speciate(config);
}

Genome Population::createFallbackGenome(const NeatConfig& config) {
    // Simple fallback: just input and output nodes, no connections
    Genome genome;

    // Input nodes
    for (int i = 1; i <= config.input_node_count; i++) {
        NodeGene node(i, i, NodeGene::INPUT, NodeGene::SIGMOID, 0.1f, static_cast<float>(i));
        genome.getNodes().add(node);
    }

    // Output nodes
    for (int i = 0; i < config.output_node_count; i++) {
        int node_id = config.input_node_count + 1 + i;
        NodeGene node(node_id, node_id, NodeGene::OUTPUT, NodeGene::SIGMOID, 0.9f, static_cast<float>(i + 1));
        genome.getNodes().add(node);
    }

    return genome;
}

NeatConfig Population::getDecayedConfig(const NeatConfig& base_config) const {
    NeatConfig decayed = base_config;
    decayed.mutation_weight_perturb_chance *= current_mutation_rate_;
    decayed.mutation_bias_perturb_chance *= current_mutation_rate_;
    decayed.mutation_add_connection_chance *= current_mutation_rate_;
    decayed.mutation_add_node_chance *= current_mutation_rate_;
	decayed.mutation_link_toggle_chance *= current_mutation_rate_;
	decayed.mutation_remove_node_chance *= current_mutation_rate_;
	decayed.mutation_remove_connection_chance *= current_mutation_rate_;
	decayed.mutation_change_activation_chance *= current_mutation_rate_;
    return decayed;
}

Genome Population::createInitialGenome(const NeatConfig& config) {
    Genome genome;

    // Add input nodes
    for (int i = 1; i <= config.input_node_count; i++) {
        float bias = 0.0f;
        NodeGene node(i, i, NodeGene::INPUT, NodeGene::SIGMOID, 0.1f,
            static_cast<float>(i) / (config.input_node_count + 1), bias);
        genome.getNodes().add(node);
    }

    // Add output nodes
    int output_start_id = config.input_node_count + 1;
    for (int i = 0; i < config.output_node_count; i++) {
        float bias = config.use_bias ?
            NeatUtils::randomDouble(config.initial_bias_min, config.initial_bias_max) : 0.0f;
        NodeGene node(output_start_id + i, output_start_id + i, NodeGene::OUTPUT,
            NodeGene::SIGMOID, 0.9f,
            static_cast<float>(i + 1) / (config.output_node_count + 1), bias);
        genome.getNodes().add(node);
    }

    // Create connections from inputs to outputs
    int connections_created = 0;
    for (int input_id = 1; input_id <= config.input_node_count; input_id++) {
        for (int output_idx = 0; output_idx < config.output_node_count; output_idx++) {
            int output_id = output_start_id + output_idx;

            if (input_id <= 0 || output_id <= 0) {
                std::cout << "CRITICAL ERROR: Invalid node IDs for connection: " << input_id << " -> " << output_id << std::endl;
                continue;
            }

            // Higher probability of initial connections
            if (NeatUtils::randomDouble(0.0, 1.0) < 0.9) {
                int inno = tracker_.get_connection_innovation_num(input_id, output_id);
                float weight = NeatUtils::randomDouble(config.initial_weight_min, config.initial_weight_max);
                ConnectionGene conn(inno, input_id, output_id, weight, true);
                genome.getConnections().add_sorted(conn);
                connections_created++;
            }
        }
    }

    //std::cout << "Initial genome: " << genome.getNodes().size() << " nodes, " << connections_created << " connections" << std::endl;
    return genome;
}

void Population::speciate(const NeatConfig& config) {
    // Clear existing species members
    for (auto& species : species_) {
        species.clearMembers();
    }

    // Assign each genome to a species
    for (auto& genome : genomes_) {
        bool assigned = false;

        // Try existing species
        for (auto& species : species_) {
            if (species.isCompatible(genome, config)) {
                species.addMember(genome);
                assigned = true;
                break;
            }
        }

        // Create new species if not assigned
        if (!assigned) {
            // Check if we've reached max species count
            if (species_.size() < config.max_species_count) {
                species_.emplace_back(genome);
            }
            else {
                // Assign to most compatible existing species
                float best_distance = std::numeric_limits<float>::max();
                Species* best_species = nullptr;

                for (auto& species : species_) {
                    float distance = species.getRepresentative().calculateGeneticDistance(genome, config);
                    if (distance < best_distance) {
                        best_distance = distance;
                        best_species = &species;
                    }
                }
                if (best_species) {
                    best_species->addMember(genome);
                }
            }
        }
    }

    // Remove species that are too small
    species_.erase(
        std::remove_if(species_.begin(), species_.end(),
            [&config](const Species& s) {
                return s.size() < config.min_species_size;
            }),
        species_.end()
    );
}

void Population::removeStaleSpecies(const NeatConfig& config) {
    species_.erase(
        std::remove_if(species_.begin(), species_.end(),
            [&config](Species& s) {
                // Protect young species
                if (s.getAge() < config.species_young_age_threshold) return false;
                return s.getGenerationsWithoutImprovement() >= config.species_stagnation_generations;
            }),
        species_.end()
    );
}

void Population::removeWeakSpecies() {
    if (species_.empty()) return;

    // First, calculate average fitness for all species (non-const iteration)
    for (auto& species : species_) {
        species.calculateAverageFitness();
    }

    // Now calculate total average fitness (const iteration)
    float total_avg_fitness = 0.0f;
    for (const auto& species : species_) {
        total_avg_fitness += species.getAverageFitness();
    }
    float average_fitness = total_avg_fitness / species_.size();

    // Remove species with below-average fitness
    species_.erase(
        std::remove_if(species_.begin(), species_.end(),
            [average_fitness](const Species& s) {
                // Keep species that are at least 50% of average fitness
                return s.getAverageFitness() < (average_fitness * 0.5f);
            }),
        species_.end()
    );
}

void Population::calculateAdjustedFitness(const NeatConfig& config) {
    for (auto& species : species_) {
        for (auto& genome : species.getMembers()) {
            float raw_fitness = genome.getRawFitness();

            // Apply complexity penalty
            float complexity_penalty = genome.getComplexity() * config.complexity_regulation;
            float adjusted = std::max(0.0f, raw_fitness - complexity_penalty);

            // Apply species age bonuses/penalties
            if (species.getAge() < config.species_young_age_threshold) {
                adjusted *= config.species_young_age_bonus;
            }
            else if (species.getAge() > config.species_young_age_threshold * 3) { // Old species
                adjusted *= config.species_old_age_penalty;
            }

            // Apply species size sharing
            adjusted /= species.size();

            genome.setAdjustedFitness(adjusted);
        }
        species.calculateAverageFitness();
    }
}

float Population::getGlobalAdjustedFitness() const {
    float total = 0.0f;
    for (const auto& species : species_) {
        total += species.getTotalAdjustedFitness();
    }
    return total;
}

void Population::createNewGeneration(const NeatConfig& config) {
    std::vector<Genome> new_genomes;
    new_genomes.reserve(config.population_size);

    // Global elitism: preserve best genomes
    if (config.elitism_global && best_genome_.getRawFitness() > 0) {
        for (int i = 0; i < config.elitism_count && i < genomes_.size(); i++) {
            // For simplicity, we'll just keep the absolute best
            // In a full implementation, you'd keep top N genomes
            new_genomes.push_back(best_genome_);
        }
    }

    // Elitism: carry over best genomes from each species FIRST
    std::vector<Genome> elite_genomes;
    for (auto& species : species_) {
        species.sortByFitness();
        size_t elite_count = std::max(static_cast<size_t>(species.size() * config.species_elitism_rate), size_t(1));
        elite_count = std::min(elite_count, species.size()); // Ensure we don't exceed bounds

        for (size_t i = 0; i < elite_count; i++) {
            elite_genomes.push_back(species.getMembers()[i]);
        }
    }

    // Add elites to new generation
    for (const auto& elite : elite_genomes) {
        if (new_genomes.size() < config.population_size) {
            new_genomes.push_back(elite);
        }
    }

    // Breed new offspring
    float global_fitness = getGlobalAdjustedFitness();

    for (auto& species : species_) {
        size_t offspring_count = species.getOffspringCount(global_fitness, config);

        for (size_t i = 0; i < offspring_count && new_genomes.size() < config.population_size; i++) {
            Genome child = species.breed(tracker_, next_node_id_, config);
            new_genomes.push_back(child);
        }
    }

    // Fill remaining spots with random breeding
    while (new_genomes.size() < config.population_size) {
        if (species_.empty()) {
            // Recreate a random genome to prevent crash
            new_genomes.push_back(createInitialGenome(config));
            continue;
        }

        int species_idx = NeatUtils::randomInt(0, static_cast<int>(species_.size()) - 1);
        Genome child = species_[species_idx].breed(tracker_, next_node_id_, config);
        new_genomes.push_back(child);
    }


    genomes_ = std::move(new_genomes);
}

void Population::evolveOneGeneration(const NeatConfig& config) {
    generation_++;

    // Check for global stagnation
    if (best_fitness_ <= previous_best_fitness_) {
        generations_without_improvement_++;
    }
    else {
        generations_without_improvement_ = 0;
        previous_best_fitness_ = best_fitness_;
    }

    // Reset population if global stagnation detected
    if (generations_without_improvement_ >= config.stagnation_generations) {
        std::cout << "Global stagnation detected - resetting population" << std::endl;
        initialize(config);
        return;
    }

    // Apply mutation rate decay
    current_mutation_rate_ *= config.mutation_rate_decay;

    // Update species age and stagnation
    for (auto& species : species_) {
        species.incrementAge();
        species.setGenerationsWithoutImprovement(species.getGenerationsWithoutImprovement() + 1);
    }

    // Calculate fitness statistics
    calculateAdjustedFitness(config);

    // Update best genome
    for (const auto& genome : genomes_) {
        if (genome.getRawFitness() > best_fitness_) {
            best_fitness_ = genome.getRawFitness();
            best_genome_ = genome;
        }
    }

    // Remove poorly performing species
    removeStaleSpecies(config);
    removeWeakSpecies();

    // Create next generation
    createNewGeneration(config);

    // Re-speciate the new generation
    speciate(config);
}

void Population::setGenomeFitness(int genome_index, float fitness) {
    if (genome_index >= 0 && genome_index < genomes_.size()) {
        genomes_[genome_index].setRawFitness(fitness);
    }
}

void Population::printStatistics() const {
    std::cout << "=== Generation " << generation_ << " ===" << std::endl;
    std::cout << "Species: " << species_.size() << std::endl;
    std::cout << "Best Fitness: " << best_fitness_ << std::endl;
    std::cout << "Population Size: " << genomes_.size() << std::endl;

    for (size_t i = 0; i < species_.size(); i++) {
        std::cout << "  Species " << i << ": " << species_[i].size()
            << " members, Best: " << species_[i].getBestFitness()
            << ", Age: " << species_[i].getAge() << std::endl;
    }
    std::cout << std::endl;
}