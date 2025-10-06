#pragma once

#include <vector>
#include <unordered_set>
#include <algorithm>
#include <stdexcept>

#include "Utils.h" 

template <typename T>
class RandomHashSet {
private:
    std::unordered_set<T> set_;
    std::vector<T> data_;

public:
    RandomHashSet() = default;

    RandomHashSet(const RandomHashSet& other)
        : set_(other.set_), data_(other.data_) {
    }

    RandomHashSet& operator=(const RandomHashSet& other) {
        if (this != &other) {
            set_ = other.set_;
            data_ = other.data_;
        }
        return *this;
    }

    RandomHashSet(RandomHashSet&& other) noexcept
        : set_(std::move(other.set_)), data_(std::move(other.data_)) {
    }

    RandomHashSet& operator=(RandomHashSet&& other) noexcept {
        if (this != &other) {
            set_ = std::move(other.set_);
            data_ = std::move(other.data_);
        }
        return *this;
    }

    bool contains(const T& object) const {
        return set_.count(object) > 0;
    }

    T& random_element() {
        if (set_.empty()) {
            throw std::runtime_error("Attempted to get random element from empty set.");
        }

        int index = NeatUtils::randomInt(0, size() - 1);

        // Add bounds checking
        if (index < 0 || index >= data_.size()) {
            throw std::runtime_error("Random index out of bounds in RandomHashSet.");
        }

        return data_.at(index);
    }

    size_t size() const {
        return data_.size();
    }

    void add(const T& object) {
        if (set_.find(object) == set_.end()) {
            set_.insert(object);
            data_.push_back(object);
        }
    }

    /**
     * @brief Get element by index (O(1)).
     */
    const T& get(size_t index) const {
        if (index >= size()) {
            throw std::out_of_range("Index out of bounds in RandomHashSet::get.");
        }
        return data_.at(index);
    }

    /**
     * @brief Get a mutable element by index (O(1)).
     * NOTE: If you modify the object in a way that changes its hash,
     * the unordered_set will become corrupted. Use with caution!
     */
    T& get(size_t index) {
        if (index >= size()) {
            throw std::out_of_range("Index " + std::to_string(index) +
                " out of bounds in RandomHashSet::get (size = " +
                std::to_string(size()) + ").");
        }
        return data_.at(index);
    }

    /**
     * @brief Remove by index (O(1) average for set, O(N) for vector erase).
     */
    void remove_at(size_t index) {
        if (index >= size()) return;

        set_.erase(data_.at(index));
        data_.erase(data_.begin() + index);
    }

    /**
     * @brief Remove by object (O(N) average for vector find, O(1) average for set erase).
     */
    void remove(const T& object) {
        if (set_.count(object) > 0) {
            set_.erase(object);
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

    /**
     * @brief Adds a gene and keeps the internal vector sorted by innovation number.
     * @tparam U The type of the object (must be convertible to T and have getInnovationNumber()).
     * @param object The gene to add.
     */
    template <typename U = T>
    void add_sorted(const U& object) {
        if (set_.find(object) != set_.end()) return; // Already exists

        int innovation_num = object.getInnovationNumber();

        // Use std::upper_bound for efficient search in a sorted range (O(log N))
        // This finds the first element whose innovation number is greater than the new one.
        auto it = std::upper_bound(data_.begin(), data_.end(), object,
            [](const U& a, const U& b) {
                return a.getInnovationNumber() < b.getInnovationNumber();
            }
        );

        // Insert at the calculated position (O(N) for insertion due to shift)
        data_.insert(it, object);
        set_.insert(object);
    }

    void print(std::ostream& os = std::cout) const {
        os << "{ ";
        for (const auto& item : data_) {
            os << item.getInnovationNumber() << " ";
        }
        os << "}\n";
    }

    /**
     * @brief Find element by ID (for types that have an 'id' member)
     * @param id The ID to search for
     * @return Pointer to the element if found, nullptr otherwise
     */
    T* find_by_id(int id) {
        // Method 1: Linear search (simple but O(n))
        for (auto& item : data_) {
            if (item.id == id) {
                return &item;
            }
        }
        return nullptr;
    }

    /**
     * @brief Const version of find_by_id
     */
    const T* find_by_id(int id) const {
        for (const auto& item : data_) {
            if (item.id == id) {
                return &item;
            }
        }
        return nullptr;
    }

    /**
     * @brief Get element by ID with bounds checking
     * @throws std::out_of_range if element not found
     */
    T& get_by_id(int id) {
        T* result = find_by_id(id);
        if (!result) {
            throw std::out_of_range("Node with ID " + std::to_string(id) + " not found in RandomHashSet");
        }
        return *result;
    }

    /**
     * @brief Const version of get_by_id
     */
    const T& get_by_id(int id) const {
        const T* result = find_by_id(id);
        if (!result) {
            throw std::out_of_range("Node with ID " + std::to_string(id) + " not found in RandomHashSet");
        }
        return *result;
    }
};