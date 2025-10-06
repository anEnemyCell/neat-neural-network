#pragma once

#include <map>
#include <utility>
#include <iostream>

/**
 * @brief Tracks all structural mutations that have ever occurred in the population.
 * Ensures every unique connection and node addition gets a unique, permanent ID.
 */
class InnovationTracker {
private:
    int next_innovation_num_ = 1;
    std::map<std::pair<int, int>, int> connection_history_;

public:
    InnovationTracker() {
        std::cout << "InnovationTracker initialized with next_innovation_num_ = " << next_innovation_num_ << std::endl;
    }

    int get_connection_innovation_num(int from_node_id, int to_node_id) {
        //std::cout << "get_connection_innovation_num called with: " << from_node_id << " -> " << to_node_id << std::endl;

        // Validate inputs
        if (from_node_id <= 0 || to_node_id <= 0) {
            std::cout << "CRITICAL: InnovationTracker received invalid node IDs: "
                << from_node_id << " -> " << to_node_id << std::endl;
            // Return a safe innovation number but log the error
            int safe_inno = next_innovation_num_++;
            std::cout << "Returning safe innovation number: " << safe_inno << std::endl;
            return safe_inno;
        }

        std::pair<int, int> key = { from_node_id, to_node_id };

        if (connection_history_.count(key)) {
            int existing = connection_history_[key];
            //std::cout << "Found existing innovation: " << existing << " for " << from_node_id << " -> " << to_node_id << std::endl;
            return existing;
        }
        else {
            int new_num = next_innovation_num_++;
            connection_history_[key] = new_num;
            //std::cout << "Created new innovation: " << new_num << " for " << from_node_id << " -> " << to_node_id << std::endl;
            //std::cout << "Next innovation number will be: " << next_innovation_num_ << std::endl;
            return new_num;
        }
    }

    int get_new_node_innovation_num() {
        int new_num = next_innovation_num_++;
        //std::cout << "Created new node innovation: " << new_num << std::endl;
        //std::cout << "Next innovation number will be: " << next_innovation_num_ << std::endl;
        return new_num;
    }

    void reset() {
        std::cout << "InnovationTracker RESET" << std::endl;
        next_innovation_num_ = 1;
        connection_history_.clear();
    }
};