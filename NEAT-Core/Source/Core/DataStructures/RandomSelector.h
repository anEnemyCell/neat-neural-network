#pragma once

#include <vector>
#include <random>
#include <stdexcept>
#include <algorithm>

template <typename T>
class RandomSelector {
public:
    RandomSelector();

    void add(const T& element, double score);
    const T& random();
    void reset();

    bool contains(const T& element) const;
    size_t size() const;
    bool empty() const;

private:
    std::vector<T> m_objects;
    std::vector<double> m_scores;
    double m_totalScore = 0.0;
    std::mt19937 m_rng;
};