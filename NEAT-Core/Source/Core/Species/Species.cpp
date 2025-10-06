#include "Species.h"
#include "../NeatConfig.h"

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
    return distance < config.species_compatibility_threshold;
}

Genome Species::breed(InnovationTracker& tracker, int& next_node_id, const NeatConfig& config) {
    if (members_.empty()) {
        throw std::runtime_error("Cannot breed from empty species");
    }

    // If only one member, clone and mutate
    if (members_.size() == 1) {
        Genome child = members_[0];
        child.mutate(tracker, next_node_id, config);
        return child;
    }

    // Sort by fitness to ensure we pick good parents
    sortByFitness();

    // Biased selection: better genomes are more likely to be chosen
    auto selectParent = [this]() -> const Genome& {
        // Use exponential selection pressure
        int idx1 = NeatUtils::randomInt(0, members_.size() - 1);
        int idx2 = NeatUtils::randomInt(0, members_.size() - 1);

        // Tournament selection: pick the better of two random genomes
        return (members_[idx1].getRawFitness() > members_[idx2].getRawFitness())
            ? members_[idx1] : members_[idx2];
        };

    const Genome& parent1 = selectParent();
    const Genome& parent2 = selectParent();

    // Always crossover when we have two different parents
    if (&parent1 != &parent2) {
        Genome child = Genome::crossover(parent1, parent2);
        child.mutate(tracker, next_node_id, config);
        return child;
    }
    else {
        // If same parent selected, clone and mutate
        Genome child = parent1;
        child.mutate(tracker, next_node_id, config);
        return child;
    }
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