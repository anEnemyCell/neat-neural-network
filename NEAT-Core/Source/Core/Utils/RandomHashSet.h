#pragma once

#include <vector>
#include <unordered_set>
#include <algorithm>
#include <stdexcept>
#include <iostream>

#include "Core/Utils/Utils.h"

template <typename T>
class RandomHashSet {
private:
    std::unordered_set<T> set_;  // For O(1) lookups with large sets
    std::vector<T> data_;        // For random access and iteration

public:
    RandomHashSet() = default;

    RandomHashSet(const RandomHashSet&) = default;
    RandomHashSet& operator=(const RandomHashSet&) = default;
    RandomHashSet(RandomHashSet&&) = default;
    RandomHashSet& operator=(RandomHashSet&&) = default;

    bool contains(const T& object) const {
        return set_.find(object) != set_.end();
    }

    T& random_element() {
        if (data_.empty()) {
            throw std::runtime_error("Attempted to get random element from empty set.");
        }
        return data_[NeatUtils::randomInt(0, data_.size() - 1)];
    }

    size_t size() const {
        return data_.size();
    }

    void add(const T& object) {
        if (set_.insert(object).second) {
            data_.push_back(object);
        }
    }

    const T& get(size_t index) const {
        return data_.at(index);
    }

    T& get(size_t index) {
        return data_.at(index);
    }

    void remove(const T& object) {
        if (set_.erase(object) > 0) {
            data_.erase(std::remove(data_.begin(), data_.end(), object), data_.end());
        }
    }

    void clear() {
        set_.clear();
        data_.clear();
    }

    const std::vector<T>& getData() const {
        return data_;
    }

    template <typename U = T>
    void add_sorted(const U& object) {
        if (!set_.insert(object).second) return;

        int innovation_num = object.getInnovationNumber();
        auto it = std::upper_bound(data_.begin(), data_.end(), object,
            [](const U& a, const U& b) {
                return a.getInnovationNumber() < b.getInnovationNumber();
            });
        data_.insert(it, object);
    }

    T* find_by_id(int id) {
        for (auto& item : data_) {
            if (item.id == id) return &item;
        }
        return nullptr;
    }

    const T* find_by_id(int id) const {
        for (const auto& item : data_) {
            if (item.id == id) return &item;
        }
        return nullptr;
    }

    // - print()
};