#include "RandomSelector.h"

template <typename T>
RandomSelector<T>::RandomSelector() : m_rng(std::random_device{}()) {}

template <typename T>
void RandomSelector<T>::add(const T& element, double score) {
    if (score <= 0.0) {
        throw std::invalid_argument("Score must be positive");
    }
    m_objects.push_back(element);
    m_scores.push_back(score);
    m_totalScore += score;
}

template <typename T>
const T& RandomSelector<T>::random() {
    if (m_objects.empty() || m_scores.empty() || m_objects.size() != m_scores.size()) {
        throw std::runtime_error("RandomSelector: invalid state");
    }

    std::uniform_real_distribution<double> dist(0.0, m_totalScore);
    double v = dist(m_rng);

    double c = 0.0;
    for (size_t i = 0; i < m_objects.size(); ++i) {
        c += m_scores[i];
        if (c > v) {
            return m_objects[i];
        }
    }

    return m_objects.back(); // fallback
}

template <typename T>
void RandomSelector<T>::reset() {
    m_objects.clear();
    m_scores.clear();
    m_totalScore = 0.0;
}

template <typename T>
bool RandomSelector<T>::contains(const T& element) const {
    return std::find(m_objects.begin(), m_objects.end(), element) != m_objects.end();
}

template <typename T>
size_t RandomSelector<T>::size() const {
    return m_objects.size();
}

template <typename T>
bool RandomSelector<T>::empty() const {
    return m_objects.empty();
}