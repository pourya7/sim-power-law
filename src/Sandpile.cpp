#include "Sandpile.h"
#include <random>
#include <chrono>

Sandpile::Sandpile(int width, int height)
    : width_(width), height_(height), total_drops_(0), current_avalanche_size_(0),
      rng_(std::chrono::steady_clock::now().time_since_epoch().count()),
      dist_x_(0, width - 1), dist_y_(0, height - 1) {
    grid_.resize(height_, std::vector<int>(width_, 0));
}

void Sandpile::reset() {
    for (auto& row : grid_) {
        std::fill(row.begin(), row.end(), 0);
    }
    avalanche_histogram_.clear();
    total_drops_ = 0;
    current_avalanche_size_ = 0;
    // Clear the topple queue
    while (!topple_queue_.empty()) {
        topple_queue_.pop();
    }
}

bool Sandpile::step() {
    // STEP LOGIC:
    // - One step = one topple OR one grain drop (never both)
    // - No grain drops while avalanche is in progress
    // - Topple must complete before next grain drop
    
    // If there's an ongoing avalanche, process one topple
    if (!topple_queue_.empty()) {
        processOneTopple();  // This adds grains to neighbors concurrently
        
        // If avalanche finished, record it in histogram
        if (topple_queue_.empty() && current_avalanche_size_ > 0) {
            avalanche_histogram_[current_avalanche_size_]++;
            current_avalanche_size_ = 0;
        }
        return true;  // Step complete - processed one topple
    }
    
    // Only reach here when NO avalanche is in progress
    // Drop a single grain at a random location
    dropGrain();
    return true;  // Step complete - dropped one grain
}

void Sandpile::dropGrain() {
    // Drop exactly ONE grain at a random position
    int x = dist_x_(rng_);
    int y = dist_y_(rng_);
    
    grid_[y][x]++;
    total_drops_++;
    
    // Check if toppling is needed (threshold is 4)
    if (grid_[y][x] >= TOPPLE_THRESHOLD) {
        topple_queue_.push({x, y});
        current_avalanche_size_ = 0;
    }
}

void Sandpile::processOneTopple() {
    if (topple_queue_.empty()) return;
    
    auto [x, y] = topple_queue_.front();
    topple_queue_.pop();
    
    // Only topple if still at or above threshold
    if (grid_[y][x] >= TOPPLE_THRESHOLD) {
        grid_[y][x] -= 4;
        current_avalanche_size_++;
        
        // CONCURRENT: Add 1 grain to each neighbor simultaneously
        // This is the only time grains are added concurrently
        // Each grain added to a neighbor counts as a drop
        
        // Left
        if (x > 0) {
            grid_[y][x - 1]++;
            total_drops_++;
            if (grid_[y][x - 1] >= TOPPLE_THRESHOLD) {
                topple_queue_.push({x - 1, y});
            }
        }
        
        // Right
        if (x < width_ - 1) {
            grid_[y][x + 1]++;
            total_drops_++;
            if (grid_[y][x + 1] >= TOPPLE_THRESHOLD) {
                topple_queue_.push({x + 1, y});
            }
        }
        
        // Top
        if (y > 0) {
            grid_[y - 1][x]++;
            total_drops_++;
            if (grid_[y - 1][x] >= TOPPLE_THRESHOLD) {
                topple_queue_.push({x, y - 1});
            }
        }
        
        // Bottom
        if (y < height_ - 1) {
            grid_[y + 1][x]++;
            total_drops_++;
            if (grid_[y + 1][x] >= TOPPLE_THRESHOLD) {
                topple_queue_.push({x, y + 1});
            }
        }
        
        // Check current cell again in case it still needs to topple
        if (grid_[y][x] >= TOPPLE_THRESHOLD) {
            topple_queue_.push({x, y});
        }
    }
}
