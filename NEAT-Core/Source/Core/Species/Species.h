#pragma once

#include "../Genome/Genome.h"
#include "../Utils/InnovationTracker.h"
#include <vector>
#include <algorithm>

class Species {
private:
    std::vector<Genome> members_;
    Genome representative_;
    float best_fitness_ = 0.0f;
    float average_fitness_ = 0.0f;
    int generations_without_improvement_ = 0;
    int age_ = 0;

public:
    Species() = default;
    explicit Species(const Genome& representative);

    void addMember(const Genome& genome);
    void clearMembers();
    void calculateAverageFitness();
    void sortByFitness();

    /**
     * @brief Breed a new genome within this species
     */
    Genome breed(InnovationTracker& tracker, int& next_node_id, const NeatConfig& config);

    /**
     * @brief Check if a genome belongs to this species based on genetic distance
     */
    bool isCompatible(const Genome& genome, const NeatConfig& config) const;

    /**
     * @brief Kill off worst performing members
     */
    void cullToBest(size_t keep_count);

    /**
     * @brief Calculate total adjusted fitness for the species
     */
    float getTotalAdjustedFitness() const;

    /**
     * @brief Get number of offspring this species should produce
     */
    size_t getOffspringCount(float total_global_fitness, const NeatConfig& config) const;

    // Getters
    std::vector<Genome>& getMembers() { return members_; } // Non-const version
    const std::vector<Genome>& getMembers() const { return members_; } // Const version
    const Genome& getRepresentative() const { return representative_; }
    float getBestFitness() const { return best_fitness_; }
    float getAverageFitness() const { return average_fitness_; }
    int getGenerationsWithoutImprovement() const { return generations_without_improvement_; }
    int getAge() const { return age_; }
    bool isEmpty() const { return members_.empty(); }
    size_t size() const { return members_.size(); }

    // Setters
    void setRepresentative(const Genome& representative) { representative_ = representative; }
    void setBestFitness(float fitness) { best_fitness_ = fitness; }
    void setGenerationsWithoutImprovement(int generations) { generations_without_improvement_ = generations; }
    void incrementAge() { age_++; }
    void reset() {
        clearMembers();
        generations_without_improvement_ = 0;
        age_ = 0;
    }
};