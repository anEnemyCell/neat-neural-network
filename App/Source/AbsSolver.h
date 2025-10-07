#pragma once

/**
 * @example AbsSolver.h
 * @brief Example of using NEAT to approximate the absolute value function
 */

#include <iostream>
#include <cmath>
#include "Core/Neat.h"

 // Fitness function for approximating abs(x)
static float evaluateAbs(const Genome& genome) {
    NeuralNetwork network = NeuralNetwork::fromGenome(genome);

    const std::vector<double> test_inputs = { -1.0, -0.9, -0.8, -0.7, -0.6, -0.5, -0.4, -0.3, -0.2, -0.1, 0.0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9 , 1.0 };
    const std::vector<double> expected_outputs = { 1.0, 0.9, 0.8, 0.7, 0.6, 0.5, 0.4, 0.3, 0.2, 0.1, 0.0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9 , 1.0 };

    double total_score = 0.0;

    for (size_t i = 0; i < test_inputs.size(); ++i) {
        try {
            std::vector<double> output = network.evaluate({ test_inputs[i] });
            double predicted = output[0];
            double expected = expected_outputs[i];

            double error = std::abs(predicted - expected);
            double score = 5.0 * (1.0 - error); // Linear penalty

            total_score += score;
        }
        catch (...) {
            return 0.1f;
        }
    }

    return static_cast<float>(total_score);
}

int solveAbs() {
    std::cout << "=== NEAT Absolute Value Approximator ===" << std::endl;

    try {
        NeatConfig config = NeatConfig::fastExploration();
        config.input_node_count = 1;
        config.output_node_count = 1;
        config.initial_weight_min = -5.0f;
        config.initial_weight_max = 5.0f;
        config.weight_clamp_min = -5.0f;
        config.weight_clamp_max = 5.0f;

        NEAT neat(config, evaluateAbs);
        neat.initialize();

        neat.evolve(2000, [](int gen, float fitness, const Genome& g) {
            if (gen % 10 == 0) {
                std::cout << "Gen " << gen << ": Fitness = " << fitness << std::endl;
            }
            });



        NeuralNetwork best = neat.getBestNetwork();

        neat.getBestGenome().print();

        std::cout << "\n=== ABS Test Results ===" << std::endl;

        for (double x : { -1.0, -0.9, -0.8, -0.7, -0.6, -0.5, -0.4, -0.3, -0.2, -0.1, 0.0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9 , 1.0 }) {
            double expected = std::abs(x);
            double predicted = best.evaluate({ x })[0];
            std::cout << "abs(" << x << ") = " << predicted << " (expected: " << expected << ")" << std::endl;
        }
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}