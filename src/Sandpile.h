#pragma once
#include <vector>
#include <unordered_map>
#include <queue>
#include <random>

class Sandpile {
public:
    Sandpile(int width, int height);
    
    bool step();                // Perform one step (drop or topple). Returns true if simulation is active.
    void reset();               // Reset the grid
    
    int getWidth() const { return width_; }
    int getHeight() const { return height_; }
    int getCell(int x, int y) const { return grid_[y][x]; }  // Inline for performance
    bool isToppling() const { return !topple_queue_.empty(); }
    
    // Direct grid access for batch rendering (avoids function call overhead)
    const std::vector<std::vector<int>>& getGrid() const { return grid_; }
    
    // Statistics
    const std::unordered_map<int, int>& getAvalancheHistogram() const { return avalanche_histogram_; }
    int getTotalDrops() const { return total_drops_; }
    
    static constexpr int TOPPLE_THRESHOLD = 4;
    
private:
    void dropGrain();           // Drop a single grain at random position
    void processOneTopple();    // Process a single topple from the queue (adds grains to neighbors concurrently)

    int width_;
    int height_;
    std::vector<std::vector<int>> grid_;
    
    // Topple queue for step-by-step avalanche processing
    std::queue<std::pair<int, int>> topple_queue_;
    int current_avalanche_size_;    // Statistics
    std::unordered_map<int, int> avalanche_histogram_; // size -> count (O(1) access)
    int total_drops_;
    
    // Random number generation
    std::mt19937 rng_;
    std::uniform_int_distribution<int> dist_x_;
    std::uniform_int_distribution<int> dist_y_;
};
