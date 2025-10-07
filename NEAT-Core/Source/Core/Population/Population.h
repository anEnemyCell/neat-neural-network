#pragma once

#include "../Species/Species.h"
#include "../Genome/Genome.h"
#include "../Utils/InnovationTracker.h"
#include "../NeatConfig.h"
#include <vector>
#include <memory>

class Population {
private:
    std::vector<Species> species_;
    std::vector<Genome> genomes_;
    InnovationTracker tracker_;
    int next_node_id_;

    int generation_ = 0;
    Genome best_genome_;
    float best_fitness_ = 0.0f;

    float current_mutation_rate_ = 1.0f;

    int generations_without_improvement_ = 0;
    float previous_best_fitness_ = 0.0f;

public:
    Population();

    /**
     * @brief Initialize population with minimal genomes
     */
    void initialize(const NeatConfig& config);

    /**
     * @brief Group genomes into species based on genetic distance
     */
    void speciate(const NeatConfig& config);

    /**
     * @brief Remove stale species that haven't improved
     */
    void removeStaleSpecies(const NeatConfig& config);

    /**
     * @brief Remove weak species with below-average fitness
     */
    void removeWeakSpecies();

    /**
     * @brief Calculate adjusted fitness for all genomes (shared within species)
     */
    void calculateAdjustedFitness(const NeatConfig& config);

    /**
     * @brief Create the next generation through selection and reproduction
     */
    void createNewGeneration(const NeatConfig& config);

    /**
     * @brief Run one complete generation of evolution
     */
    void evolveOneGeneration(const NeatConfig& config);

    /**
     * @brief Get the current best genome
     */
    const Genome& getBestGenome() const { return best_genome_; }

    /**
     * @brief Get current generation number
     */
    int getGeneration() const { return generation_; }

    /**
     * @brief Get all genomes in the population
     */
    const std::vector<Genome>& getGenomes() const { return genomes_; }

    /**
     * @brief Get all species
     */
    const std::vector<Species>& getSpecies() const { return species_; }

    /**
     * @brief Set raw fitness for all genomes (user must implement evaluation)
     */
    void setGenomeFitness(int genome_index, float fitness);

    /**
     * @brief Print population statistics
     */
    void printStatistics() const;

private:
    /**
     * @brief Create a minimal initial genome with input and output nodes
     */
    Genome createInitialGenome(const NeatConfig& config);

    /**
     * @brief Get total adjusted fitness across all species
     */
    float getGlobalAdjustedFitness() const;

    Genome createFallbackGenome(const NeatConfig& config);

    NeatConfig getDecayedConfig(const NeatConfig& base_config) const;
};