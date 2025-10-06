/**
 * @example XORSolver.cpp
 * @brief Example of using NEAT to solve the XOR problem
 */

#include <iostream>
#include <cmath>
#include "Core/Neat.h"

 // Fitness function for XOR problem
float evaluateXOR(const Genome& genome) {
    NeuralNetwork network = NeuralNetwork::fromGenome(genome);

    const std::vector<std::vector<double>> test_cases = {
        {0.0, 0.0}, {0.0, 1.0}, {1.0, 0.0}, {1.0, 1.0}
    };
    const std::vector<double> expected_outputs = { 0.0, 1.0, 1.0, 0.0 };

    double total_score = 0.0;
    int correct_predictions = 0;

    for (size_t i = 0; i < test_cases.size(); ++i) {
        try {
            std::vector<double> output = network.evaluate(test_cases[i]);
            double predicted = output[0];
            double expected = expected_outputs[i];

            // Use inverse squared error for better gradient
            double error = std::abs(predicted - expected);
            double case_score = 4.0 * (1.0 - (error * error)); // Scale up for better gradient

            // Strong bonus for correct classification
            bool is_correct = (predicted < 0.5 && expected == 0.0) ||
                (predicted >= 0.5 && expected == 1.0);

            if (is_correct) {
                case_score += 2.0;  // Bonus for correct classification
                correct_predictions++;
            }

            total_score += case_score;
        }
        catch (const std::exception& e) {
            return 0.1f; // Small fitness instead of 0 for invalid networks
        }
    }

    // MASSIVE bonus for solving all cases correctly
    if (correct_predictions == 4) {
        total_score += 20.0;  // Huge bonus for perfect solution
        //std::cout << "PERFECT SOLUTION FOUND!" << std::endl;
    }

    return static_cast<float>(total_score);
}

int main() {
    std::cout << "=== NEAT XOR Solver Example ===" << std::endl;

    try {
        // Create configuration for XOR problem
        NeatConfig config = NeatConfig::xorConfig();
        config.population_size = 500;
        //config.mutation_add_connection_chance = 0.1f;

        // Create NEAT instance with custom configuration
        NEAT neat(config, evaluateXOR);

        // Initialize population
        neat.initialize();

        neat.printConfig();
        std::cout << "\nEvolving for 100 generations..." << std::endl;

        // Evolve with progress callback
        // Add this callback to see species information
        // Evolve with detailed progress callback
        neat.evolve(100, [&neat](int generation, float best_fitness, const Genome& best_genome) {
            if (generation % 5 == 0) {  // More frequent updates
                const auto& species = neat.getSpecies();

                // Count active species (with more than 1 member)
                int active_species = 0;
                for (const auto& s : species) {
                    if (s.size() > 1) active_species++;
                }

                // Count hidden nodes in best genome
                int hidden_nodes = 0;
                for (const auto& node : best_genome.getNodes().getData()) {
                    if (node.type == NodeGene::HIDDEN) hidden_nodes++;
                }

                std::cout << "Gen " << generation << ": "
                    << "Fit=" << best_fitness
                    << ", Species=" << species.size() << "(" << active_species << " active)"
                    << ", Nodes=" << best_genome.getNodes().size() << "(" << hidden_nodes << " hidden)"
                    << ", Conns=" << best_genome.getConnections().size()
                    << std::endl;

                // Test the current best network with thresholds
                if (generation % 20 == 0) {  // Less frequent detailed output
                    NeuralNetwork network = NeuralNetwork::fromGenome(best_genome);
                    std::vector<std::vector<double>> tests = { {0,0}, {0,1}, {1,0}, {1,1} };
                    std::vector<double> expected = { 0, 1, 1, 0 };

                    std::cout << "  Detailed outputs: ";
                    int correct = 0;
                    for (size_t i = 0; i < tests.size(); i++) {
                        auto output = network.evaluate(tests[i]);
                        double result = output[0];
                        bool is_correct = (result < 0.5 && expected[i] == 0) ||
                            (result >= 0.5 && expected[i] == 1);
                        if (is_correct) correct++;
                        std::cout << result << "(" << (is_correct ? "yes" : "no") << ") ";
                    }
                    std::cout << "-> " << correct << "/4 correct" << std::endl;
                }
            }
            });

        // Get and test results
        NeuralNetwork best_network = neat.getBestNetwork();

        std::cout << "\n=== RESULTS ===" << std::endl;
        std::cout << "Final generation: " << neat.getGeneration() << std::endl;
        std::cout << "Best fitness: " << neat.getBestGenome().getRawFitness() << std::endl;

        neat.getBestGenome().print();

        // Test the network
        std::vector<std::vector<double>> test_cases = {
            {0.0, 0.0}, {0.0, 1.0}, {1.0, 0.0}, {1.0, 1.0}
        };

        std::cout << "\nXOR Test Results:" << std::endl;
        for (const auto& inputs : test_cases) {
            std::vector<double> outputs = best_network.evaluate(inputs);
            double expected = (inputs[0] != inputs[1]) ? 1.0 : 0.0;
            std::cout << "XOR(" << inputs[0] << ", " << inputs[1] << ") = "
                << outputs[0] << " (expected: " << expected << ")" << std::endl;
        }

    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}