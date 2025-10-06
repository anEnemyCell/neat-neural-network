#pragma once

#include <random>
#include <chrono>

/**
 * @brief Utility namespace for common NEAT operations.
 * This handles random number generation, which is crucial for mutation.
 */
namespace NeatUtils {
    // Shared random number generator engine, seeded once.
    inline std::mt19937 rng(std::chrono::high_resolution_clock::now().time_since_epoch().count());

    /**
     * @brief Generates a random double between min and max (inclusive/exclusive boundary depends on the distribution).
     * @param min The lower bound.
     * @param max The upper bound.
     * @return A random double in the range [min, max].
     */
    inline double randomDouble(double min, double max) {
        std::uniform_real_distribution<> dist(min, max);
        return dist(rng);
    }

    /**
     * @brief Generates a random integer between min and max (inclusive).
     * @param min The lower bound.
     * @param max The upper bound.
     * @return A random integer in the range [min, max].
     */
    inline int randomInt(int min, int max) {
        // Uniform distribution for integers is inclusive on both ends
        std::uniform_int_distribution<> dist(min, max);
        return dist(rng);
    }

    /**
     * @brief A simple utility to check if an element is present in a vector.
     * @tparam T The type of the element.
     * @param vec The vector to search.
     * @param val The value to find.
     * @return True if the value is found, false otherwise.
     */
    template <typename T>
    bool contains(const std::vector<T>& vec, const T& val) {
        return std::find(vec.begin(), vec.end(), val) != vec.end();
    }

    template <typename T>
    inline T clamp(T value, T min, T max) {
        return (value < min) ? min : (value > max) ? max : value;
    }

    /**
     * @brief Random boolean with given probability
     */
    inline bool randomBool(double probability = 0.5) {
        return randomDouble(0.0, 1.0) < probability;
    }

    /**
     * @brief Random sign (-1 or 1)
     */
    inline int randomSign() {
        return randomBool() ? 1 : -1;
    }

    /**
     * @brief Gaussian random number
     */
    inline double randomGaussian(double mean = 0.0, double stddev = 1.0) {
        std::normal_distribution<double> dist(mean, stddev);
        return dist(rng);
    }
}
