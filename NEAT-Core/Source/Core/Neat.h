#pragma once

/**
 * @file Neat.h
 * @brief Main header for the NEAT (NeuroEvolution of Augmenting Topologies) library.
 *
 * This header provides a unified interface for using the NEAT evolutionary algorithm.
 * Include this single header to access all NEAT functionality.
 */

 // Core NEAT components
#include "Genome/Gene.h"
#include "Genome/NodeGene.h"
#include "Genome/ConnectionGene.h"
#include "Genome/Genome.h"
#include "Network/NeuralNetwork.h"
#include "Population/Population.h"
#include "Species/Species.h"
#include "Utils/InnovationTracker.h"
#include "Utils/RandomHashSet.h"
#include "Utils/Utils.h"
#include "NeatConfig.h"  // Now contains the NeatConfig struct

namespace neat {

    /**
     * @brief Main class for managing NEAT evolution.
     *
     * This class provides a high-level interface for evolving neural networks
     * using the NEAT algorithm. It handles population management, evolution,
     * and fitness evaluation.
     */
    class NEAT {
    private:
        Population population_;
        NeatConfig config_;
        std::function<float(const Genome&)> fitness_function_;
        bool is_initialized_ = false;

    public:
        /**
         * @brief Construct a new NEAT instance with custom configuration.
         * @param config NEAT configuration parameters
         * @param fitness_function The function to evaluate genome fitness
         */
        NEAT(const NeatConfig& config = NeatConfig(),
            std::function<float(const Genome&)> fitness_function = nullptr)
            : config_(config), fitness_function_(fitness_function) {

            if (!config_.validate()) {
                throw std::invalid_argument("Invalid NEAT configuration");
            }
        }

        /**
         * @brief Initialize the NEAT population.
         *
         * Creates the initial population of genomes with minimal networks.
         * Must be called before evolve().
         */
        void initialize() {
            population_.initialize(config_);
            is_initialized_ = true;
        }

        /**
         * @brief Set the fitness evaluation function.
         * @param fitness_function Function that takes a Genome and returns its fitness (higher is better).
         */
        void setFitnessFunction(std::function<float(const Genome&)> fitness_function) {
            fitness_function_ = fitness_function;
        }

        /**
         * @brief Update the NEAT configuration.
         * @param config New configuration parameters
         */
        void setConfig(const NeatConfig& config) {
            if (!config.validate()) {
                throw std::invalid_argument("Invalid NEAT configuration");
            }
            config_ = config;
            // Reinitialize if already initialized
            if (is_initialized_) {
                initialize();
            }
        }

        /**
         * @brief Get the current configuration.
         */
        const NeatConfig& getConfig() const {
            return config_;
        }

        /**
         * @brief Run evolution for a specified number of generations.
         * @param generations Number of generations to evolve.
         * @param callback Optional callback function called after each generation.
         */
        void evolve(int generations, std::function<void(int, float, const Genome&)> callback = nullptr) {
            if (!is_initialized_) {
                throw std::runtime_error("NEAT not initialized. Call initialize() first.");
            }
            if (!fitness_function_) {
                throw std::runtime_error("No fitness function set. Call setFitnessFunction() first.");
            }

            for (int gen = 0; gen < generations; gen++) {
                // Evaluate all genomes
                const auto& genomes = population_.getGenomes();
                for (size_t i = 0; i < genomes.size(); i++) {
                    float fitness = fitness_function_(genomes[i]);
                    population_.setGenomeFitness(i, fitness);
                }

                // Evolve to next generation
                population_.evolveOneGeneration(config_);

                // Call callback if provided
                if (callback) {
                    const Genome& best_genome = population_.getBestGenome();
                    callback(gen, best_genome.getRawFitness(), best_genome);
                }
            }
        }

        /**
         * @brief Run evolution until a fitness threshold is reached.
         * @param target_fitness Stop when best fitness reaches this value.
         * @param max_generations Maximum generations to run (0 = unlimited).
         * @param callback Optional callback function called after each generation.
         * @return The generation when target was reached, or -1 if not reached.
         */
        int evolveUntil(float target_fitness, int max_generations = 0,
            std::function<void(int, float, const Genome&)> callback = nullptr) {
            if (!is_initialized_) {
                throw std::runtime_error("NEAT not initialized. Call initialize() first.");
            }
            if (!fitness_function_) {
                throw std::runtime_error("No fitness function set. Call setFitnessFunction() first.");
            }

            int gen = 0;
            while (max_generations == 0 || gen < max_generations) {
                // Evaluate all genomes
                const auto& genomes = population_.getGenomes();
                for (size_t i = 0; i < genomes.size(); i++) {
                    float fitness = fitness_function_(genomes[i]);
                    population_.setGenomeFitness(i, fitness);
                }

                // Check if target fitness reached
                const Genome& best_genome = population_.getBestGenome();
                float best_fitness = best_genome.getRawFitness();

                if (callback) {
                    callback(gen, best_fitness, best_genome);
                }

                if (best_fitness >= target_fitness) {
                    return gen;
                }

                // Evolve to next generation
                population_.evolveOneGeneration(config_);
                gen++;
            }

            return -1; // Target not reached
        }

        /**
         * @brief Get the best genome from the current population.
         * @return The genome with the highest fitness.
         */
        const Genome& getBestGenome() const {
            return population_.getBestGenome();
        }

        /**
         * @brief Get the best neural network from the current population.
         * @return A NeuralNetwork created from the best genome.
         */
        NeuralNetwork getBestNetwork() const {
            return NeuralNetwork::fromGenome(population_.getBestGenome());
        }

        /**
         * @brief Get the current generation number.
         */
        int getGeneration() const {
            return population_.getGeneration();
        }

        /**
         * @brief Get the entire current population.
         */
        const std::vector<Genome>& getPopulation() const {
            return population_.getGenomes();
        }

        /**
         * @brief Get information about species in the current population.
         */
        const std::vector<Species>& getSpecies() const {
            return population_.getSpecies();
        }

        /**
         * @brief Print current population statistics.
         */
        void printStats() const {
            population_.printStatistics();
        }

        /**
         * @brief Print current configuration.
         */
        void printConfig() const {
            config_.print();
        }

        /**
         * @brief Reset the evolution (clear population and start over).
         */
        void reset() {
            population_.initialize(config_);
        }

        /**
         * @brief Save the best genome to a file.
         * @param filename File to save to.
         */
        /*
        void saveBestGenome(const std::string& filename) const {
            // Implementation remains the same as before
            std::ofstream file(filename);
            if (!file.is_open()) {
                throw std::runtime_error("Cannot open file for writing: " + filename);
            }

            const Genome& best = population_.getBestGenome();
            file << "NEAT Genome v1.0\n";
            file << "Fitness: " << best.getRawFitness() << "\n";

            // Save nodes
            const auto& nodes = best.getNodes().getData();
            file << "Nodes: " << nodes.size() << "\n";
            for (const auto& node : nodes) {
                file << node.id << " " << static_cast<int>(node.type) << " "
                    << static_cast<int>(node.activation) << "\n";
            }

            // Save connections
            const auto& connections = best.getConnections().getData();
            file << "Connections: " << connections.size() << "\n";
            for (const auto& conn : connections) {
                file << conn.in_node_id << " " << conn.out_node_id << " "
                    << conn.weight << " " << conn.enabled << " "
                    << conn.getInnovationNumber() << "\n";
            }

            file.close();
        }
        */
    };

} // namespace neat

// Convenience typedef for the main NEAT class
using NEAT = neat::NEAT;