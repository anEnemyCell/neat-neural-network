#include "RandomHashSet.h"

template <typename T>
RandomHashSet<T>::RandomHashSet() : m_rng(std::random_device{}()) {}

template <typename T>
bool RandomHashSet<T>::add(const T& object) {
    if (m_set.contains(object)) return false;
    m_set.insert(object);
    m_data.push_back(object);
    return true;
}

template <typename T>
bool RandomHashSet<T>::contains(const T& object) const {
    return m_set.contains(object);
}

template <typename T>
T& RandomHashSet<T>::get(size_t index) {
    if (index >= m_data.size()) {
        throw std::out_of_range("Index out of bounds");
    }
    return m_data[index];
}

template <typename T>
T& RandomHashSet<T>::get(const T& object) {
    auto it = std::find(m_data.begin(), m_data.end(), object);
    if (it == m_data.end()) {
        throw std::out_of_range("Object not found");
    }
    return *it;
}

template <typename T>
T& RandomHashSet<T>::getRandomElement() {
    if (m_data.empty()) {
        throw std::out_of_range("RandomHashSet is empty");
    }
    std::uniform_int_distribution<size_t> dist(0, m_data.size() - 1);
    return m_data[dist(m_rng)];
}

template <typename T>
bool RandomHashSet<T>::remove(size_t index) {
    if (index >= m_data.size()) return false;
    T value = m_data[index];
    m_set.erase(value);
    m_data.erase(m_data.begin() + index);
    return true;
}

template <typename T>
bool RandomHashSet<T>::remove(const T& object) {
    if (!m_set.contains(object)) return false;
    m_set.erase(object);
    auto it = std::find(m_data.begin(), m_data.end(), object);
    if (it != m_data.end()) {
        m_data.erase(it);
    }
    return true;
}

template <typename T>
void RandomHashSet<T>::clear() {
    m_set.clear();
    m_data.clear();
}

template <typename T>
size_t RandomHashSet<T>::size() const {
    return m_data.size();
}