#include "Species.h"

#include "Core/NeatConfig.h"
#include <Core/Utils/Utils.h>

Species::Species(const Genome& representative)
    : representative_(representative) {
    members_.push_back(representative);
    best_fitness_ = representative.getRawFitness();
}

void Species::addMember(const Genome& genome) {
    members_.push_back(genome);

    // Update best fitness if needed
    if (genome.getRawFitness() > best_fitness_) {
        best_fitness_ = genome.getRawFitness();
        generations_without_improvement_ = 0; // RESET STAGNATION COUNTER
    }
}

void Species::clearMembers() {
    members_.clear();
}

void Species::calculateAverageFitness() {
    if (members_.empty()) {
        average_fitness_ = 0.0f;
        return;
    }

    float total = 0.0f;
    for (const auto& genome : members_) {
        total += genome.getAdjustedFitness();
    }
    average_fitness_ = total / members_.size();
}

void Species::sortByFitness() {
    std::sort(members_.begin(), members_.end(),
        [](const Genome& a, const Genome& b) {
            return a.getRawFitness() > b.getRawFitness();
        });
}

bool Species::isCompatible(const Genome& genome, const NeatConfig& config) const {
    float distance = representative_.calculateGeneticDistance(genome, config);
    float adjusted_threshold = config.species_compatibility_threshold * config.species_compatibility_mod;
    return distance < adjusted_threshold;
}

Genome Species::breed(InnovationTracker& tracker, int& next_node_id, const NeatConfig& config) {
    if (members_.empty()) {
        throw std::runtime_error("Cannot breed from empty species");
    }

    // Tournament selection with configurable selection power
    auto tournamentSelect = [this, &config]() -> const Genome& {
        int tournament_size = std::max(2, static_cast<int>(members_.size() * config.selection_tournament_size));
        tournament_size = std::min(tournament_size, static_cast<int>(members_.size()));

        if (config.crossover_fitness_based) {
            // Fitness-based tournament selection with selection power
            const Genome* best = nullptr;
            for (int i = 0; i < tournament_size; i++) {
                int idx = NeatUtils::randomInt(0, members_.size() - 1);
                if (!best) {
                    best = &members_[idx];
                }
                else {
                    // Apply selection power - higher power means stronger selection pressure
                    // Avoid division by zero
                    float current_fitness = members_[idx].getRawFitness();
                    float best_fitness = best->getRawFitness();

                    if (best_fitness == 0.0f) {
                        // If best has zero fitness, always take the new one if it has positive fitness
                        if (current_fitness > 0.0f) {
                            best = &members_[idx];
                        }
                    }
                    else {
                        float fitness_ratio = current_fitness / best_fitness;
                        float selection_prob = std::pow(fitness_ratio, config.selection_power);

                        if (NeatUtils::randomBool(selection_prob)) {
                            best = &members_[idx];
                        }
                    }
                }
            }
            return *best;
        }
        else {
            // Random selection (no fitness bias)
            int idx = NeatUtils::randomInt(0, members_.size() - 1);
            return members_[idx];
        }
        };

    const Genome& parent1 = tournamentSelect();

    // 80% chance to use crossover, 20% chance to clone
    if (members_.size() > 1 && NeatUtils::randomBool(0.8)) {
        const Genome& parent2 = tournamentSelect();

        // Ensure we have two different parents
        int attempts = 0;
        while (&parent1 == &parent2 && attempts < 10) {
            const Genome& newParent2 = tournamentSelect();
            if (&parent1 != &newParent2) {
                // Use the new parent and break
                Genome child = Genome::crossover(parent1, newParent2, config);
                child.mutate(tracker, next_node_id, config);
                return child;
            }
            attempts++;
        }

        // If we still have the same parent after attempts, do crossover anyway
        // or fall back to mutation only
        if (&parent1 == &parent2) {
            // Fall back to mutation only
            Genome child = parent1;
            child.mutate(tracker, next_node_id, config);
            return child;
        }
        else {
            Genome child = Genome::crossover(parent1, parent2, config);
            child.mutate(tracker, next_node_id, config);
            return child;
        }
    }

    // Clone and mutate
    Genome child = parent1;
    child.mutate(tracker, next_node_id, config);
    return child;
}

void Species::cullToBest(size_t keep_count) {
    if (members_.size() <= keep_count) return;

    sortByFitness();
    members_.resize(keep_count);
}

float Species::getTotalAdjustedFitness() const {
    float total = 0.0f;
    for (const auto& genome : members_) {
        total += genome.getAdjustedFitness();
    }
    return total;
}

size_t Species::getOffspringCount(float total_global_fitness, const NeatConfig& config) const {
    float species_fitness = getTotalAdjustedFitness();
    float proportion = species_fitness / total_global_fitness;

    size_t offspring = static_cast<size_t>(proportion * config.population_size);

    // Ensure EVERY species gets at least 1 offspring
    return std::max(static_cast<size_t>(1), offspring);
}