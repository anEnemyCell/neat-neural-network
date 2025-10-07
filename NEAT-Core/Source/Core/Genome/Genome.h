#pragma once

#include "NodeGene.h"
#include "ConnectionGene.h"
#include <Core/Utils/RandomHashSet.h>
#include <Core/NeatConfig.h>
#include <Core/Utils/InnovationTracker.h>

class NeuralNetwork;

class Genome {
public:
    Genome() = default;

    const RandomHashSet<NodeGene>& getNodes() const { return nodes_; }
    RandomHashSet<NodeGene>& getNodes() { return nodes_; }

    const RandomHashSet<ConnectionGene>& getConnections() const { return connections_; }
    RandomHashSet<ConnectionGene>& getConnections() { return connections_; }

    float getRawFitness() const { return raw_fitness_; }
    void setRawFitness(float fitness) { raw_fitness_ = fitness; }

    float getAdjustedFitness() const { return adjusted_fitness_; }
    void setAdjustedFitness(float fitness) { adjusted_fitness_ = fitness; }

    size_t getSpeciesId() const { return species_id_; }
    void setSpeciesId(size_t id) { species_id_ = id; }

    /**
     * @brief Calculates the genetic distance between this genome and another.
     * Required for Speciation.
     * @param other The genome to compare against.
     * @return A float representing the distance.
     */
    float calculateGeneticDistance(const Genome& other, const NeatConfig& config) const;

    /**
     * @brief Creates a new offspring genome from two parent genomes.
     * Required for Reproduction (Crossover).
     * @param parent1 The fitter parent.
     * @param parent2 The less fit parent.
     * @return A new Genome object (the offspring).
     */
    static Genome crossover(const Genome& parent1, const Genome& parent2, const NeatConfig& config);

    /**
     * @brief Applies a random structural or weight change to the genome.
     * Required for Mutation.
     */
    void mutate(InnovationTracker& tracker, int& next_node_id, const NeatConfig& config);

    /**
     * @brief Helper to check the highest node ID currently in use.
     * Essential for ensuring new node mutations don't reuse IDs.
     */
    int getHighestNodeId() const;

    /**
     * @brief Print the genome structure in readable format
     */
    void print(std::ostream& os = std::cout) const;

    /**
     * @brief Print brief summary of genome
     */
    void printSummary(std::ostream& os = std::cout) const;

    inline bool isFull(const NeatConfig& config) const {
        return nodes_.size() >= config.max_nodes ||
            connections_.size() >= config.max_connections;
    }

    inline bool wouldExceedNodeLimit(const NeatConfig& config) const {
        return nodes_.size() >= config.max_nodes;
    }

    inline bool wouldExceedConnectionLimit(const NeatConfig& config) const {
        return connections_.size() >= config.max_connections;
    }

    inline float getComplexity() const {
        return nodes_.size() + connections_.size() * 0.5f;
    }

private:
    void mutateWeights(const NeatConfig& config);
    void mutateBias(const NeatConfig& config);
    void mutateAddConnection(InnovationTracker& tracker, const NeatConfig& config);
    void mutateAddNode(InnovationTracker& tracker, int& next_node_id, const NeatConfig& config);
    void mutateLinkToggle(const NeatConfig& config);
    void mutateRemoveNode();
    void mutateRemoveConnection();
    void mutateActivationFunction(const NeatConfig& config);

private:
    RandomHashSet<NodeGene> nodes_;
    RandomHashSet<ConnectionGene> connections_;

    float raw_fitness_ = 0.0f;
    float adjusted_fitness_ = 0.0f;
    size_t species_id_ = 0;
};