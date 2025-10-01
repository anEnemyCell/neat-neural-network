#pragma once
#include <unordered_set>
#include <vector>
#include <stdexcept>
#include <algorithm>
#include <random>

template <typename T>
class RandomHashSet {
public:
    RandomHashSet();

    bool add(const T& object);
    bool contains(const T& object) const;

    T& get(size_t index);
    T& get(const T& object);
    T& getRandomElement();

    bool remove(size_t index);
    bool remove(const T& object);
    void clear();

    size_t size() const;

private:
    std::unordered_set<T> m_set;
    std::vector<T> m_data;
    mutable std::mt19937 m_rng;
};