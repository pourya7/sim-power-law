#include "GUI.h"
#include <cmath>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <optional>
#include <thread>
#include <chrono>
#include <vector>

GUI::GUI()
    : window_(sf::VideoMode({WINDOW_WIDTH, WINDOW_HEIGHT}), "Sandpile Avalanche Simulation", sf::Style::Close),
      sandpile_(std::make_unique<Sandpile>(GRID_SIZE, GRID_SIZE)),
      running_(false),
      paused_(false),
      steps_per_second_(100),
      dragging_slider_(false),
      accumulated_time_(0.0),
      font_loaded_(false),
      show_tooltip_(false),
      tooltip_size_(0),
      tooltip_count_(0),
      grid_vertices_(sf::PrimitiveType::Triangles, GRID_SIZE * GRID_SIZE * 6) {
    
    window_.setFramerateLimit(60);
    last_step_time_ = std::chrono::steady_clock::now();
    
    // Initialize color lookup table for performance
    initColorTable();
    
    // Initialize vertex array positions (these don't change)
    const float cell_size = static_cast<float>(GRID_CELL_SIZE - 1);
    for (int y = 0; y < GRID_SIZE; ++y) {
        for (int x = 0; x < GRID_SIZE; ++x) {
            int idx = (y * GRID_SIZE + x) * 6;
            float px = static_cast<float>(x * GRID_CELL_SIZE + 10);
            float py = static_cast<float>(y * GRID_CELL_SIZE + 10);
            
            // Two triangles per cell (6 vertices)
            // Triangle 1
            grid_vertices_[idx + 0].position = sf::Vector2f(px, py);
            grid_vertices_[idx + 1].position = sf::Vector2f(px + cell_size, py);
            grid_vertices_[idx + 2].position = sf::Vector2f(px, py + cell_size);
            // Triangle 2
            grid_vertices_[idx + 3].position = sf::Vector2f(px + cell_size, py);
            grid_vertices_[idx + 4].position = sf::Vector2f(px + cell_size, py + cell_size);
            grid_vertices_[idx + 5].position = sf::Vector2f(px, py + cell_size);
        }
    }
    
    // Try to load a font (you may need to adjust the path or use a system font)
    if (font_.openFromFile("C:/Windows/Fonts/arial.ttf")) {
        font_loaded_ = true;
    }
    
    // Setup buttons - at bottom left of window
    float button_y = WINDOW_HEIGHT - BUTTON_HEIGHT - 20;
    
    start_button_.setSize(sf::Vector2f(BUTTON_WIDTH, BUTTON_HEIGHT));
    start_button_.setPosition(sf::Vector2f(BUTTON_MARGIN, button_y));
    start_button_.setFillColor(sf::Color(0, 150, 0));
    
    pause_button_.setSize(sf::Vector2f(BUTTON_WIDTH, BUTTON_HEIGHT));
    pause_button_.setPosition(sf::Vector2f(BUTTON_MARGIN + BUTTON_WIDTH + 20, button_y));
    pause_button_.setFillColor(sf::Color(200, 150, 0));
    
    reset_button_.setSize(sf::Vector2f(BUTTON_WIDTH, BUTTON_HEIGHT));
    reset_button_.setPosition(sf::Vector2f(BUTTON_MARGIN + 2 * (BUTTON_WIDTH + 20), button_y));
    reset_button_.setFillColor(sf::Color(150, 0, 0));
    
    // Setup speed slider
    float slider_x = BUTTON_MARGIN + 3 * (BUTTON_WIDTH + 20) + 20;
    float slider_y = button_y + 15;
    
    slider_track_.setSize(sf::Vector2f(SLIDER_WIDTH, 8));
    slider_track_.setPosition(sf::Vector2f(slider_x, slider_y));
    slider_track_.setFillColor(sf::Color(100, 100, 100));
    
    slider_handle_.setSize(sf::Vector2f(16, SLIDER_HEIGHT));
    slider_handle_.setFillColor(sf::Color(50, 100, 200));
}

void GUI::initColorTable() {
    color_table_[0] = sf::Color(25, 25, 30);      // Empty - dark gray
    color_table_[1] = sf::Color(255, 200, 100);   // 1 grain - yellow-orange
    color_table_[2] = sf::Color(255, 150, 50);    // 2 grains - orange
    color_table_[3] = sf::Color(255, 100, 0);     // 3 grains - dark orange
    color_table_[4] = sf::Color(200, 0, 0);       // 4+ grains - red (toppling)
}

void GUI::run() {
    while (window_.isOpen()) {
        handleEvents();
        update();
        render();
    }
}

void GUI::handleEvents() {
    while (const std::optional event = window_.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window_.close();
        }
        
        if (const auto* mouseEvent = event->getIf<sf::Event::MouseButtonPressed>()) {
            sf::Vector2f mousePos(static_cast<float>(mouseEvent->position.x), 
                                   static_cast<float>(mouseEvent->position.y));
            
            // Check Start button
            if (start_button_.getGlobalBounds().contains(mousePos)) {
                running_ = true;
                paused_ = false;
                last_step_time_ = std::chrono::steady_clock::now();
                accumulated_time_ = 0.0;
            }
            
            // Check Pause button
            if (pause_button_.getGlobalBounds().contains(mousePos)) {
                paused_ = !paused_;
                if (!paused_) {
                    last_step_time_ = std::chrono::steady_clock::now();
                    accumulated_time_ = 0.0;
                }
            }
            
            // Check Reset button
            if (reset_button_.getGlobalBounds().contains(mousePos)) {
                sandpile_->reset();
                running_ = false;
                paused_ = false;
                accumulated_time_ = 0.0;
            }
            
            // Check slider
            sf::FloatRect slider_area({slider_track_.getPosition().x - 10, 
                                       slider_track_.getPosition().y - 10},
                                      {static_cast<float>(SLIDER_WIDTH + 20), static_cast<float>(SLIDER_HEIGHT + 10)});
            if (slider_area.contains(mousePos)) {
                dragging_slider_ = true;
            }
        }
        
        if (event->is<sf::Event::MouseButtonReleased>()) {
            dragging_slider_ = false;
        }
        
        if (const auto* mouseMoveEvent = event->getIf<sf::Event::MouseMoved>()) {
            if (dragging_slider_) {
                float mouse_x = static_cast<float>(mouseMoveEvent->position.x);
                float slider_start = slider_track_.getPosition().x;
                float slider_end = slider_start + SLIDER_WIDTH;
                
                // Clamp mouse position to slider range
                float clamped_x = std::max(slider_start, std::min(mouse_x, slider_end));
                float ratio = (clamped_x - slider_start) / SLIDER_WIDTH;
                
                // Map to speed range (1-1000) using logarithmic scale for better control
                float log_min = std::log10(static_cast<float>(MIN_SPEED));
                float log_max = std::log10(static_cast<float>(MAX_SPEED));
                float log_speed = log_min + ratio * (log_max - log_min);
                steps_per_second_ = static_cast<int>(std::pow(10.0f, log_speed));
                steps_per_second_ = std::max(MIN_SPEED, std::min(steps_per_second_, MAX_SPEED));
            }
            
            // Track mouse position for tooltip
            mouse_position_ = mouseMoveEvent->position;
        }
    }
}

void GUI::update() {
    if (running_ && !paused_) {
        auto now = std::chrono::steady_clock::now();
        double delta = std::chrono::duration<double>(now - last_step_time_).count();
        last_step_time_ = now;
        
        // Calculate how much time has passed and how many steps to perform
        double seconds_per_step = 1.0 / steps_per_second_;
        accumulated_time_ += delta;
        
        // Calculate max steps per frame based on speed (higher speed = more steps allowed)
        int max_steps_per_frame = std::max(100, steps_per_second_ / 10);
        int steps_this_frame = 0;
        
        // Perform steps
        while (accumulated_time_ >= seconds_per_step && steps_this_frame < max_steps_per_frame) {
            sandpile_->step();
            accumulated_time_ -= seconds_per_step;
            steps_this_frame++;
        }
        
        // If we're falling behind, cap accumulated time to prevent spiral
        if (accumulated_time_ > 0.5) {
            accumulated_time_ = 0.0;
        }
    }
}

void GUI::render() {
    window_.clear(sf::Color(30, 30, 35));  // Dark background
    
    drawGrid();
    drawLegend();
    drawButtons();
    drawSpeedSlider();
    drawPowerLawPlot();
    
    window_.display();
    
    // Reduce CPU usage by sleeping when paused or not running
    if (!running_ || paused_) {
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
}

void GUI::drawGrid() {
    // Draw dark background for grid (creates dark grid lines)
    sf::RectangleShape gridBg(sf::Vector2f(GRID_DISPLAY_SIZE, GRID_DISPLAY_SIZE));
    gridBg.setPosition(sf::Vector2f(10, 10));
    gridBg.setFillColor(sf::Color(15, 15, 18));  // Slightly darker than cells
    window_.draw(gridBg);
    
    // Update vertex colors from grid state (batch update)
    const auto& grid = sandpile_->getGrid();
    for (int y = 0; y < GRID_SIZE; ++y) {
        for (int x = 0; x < GRID_SIZE; ++x) {
            int height = grid[y][x];
            sf::Color color = getColorForHeight(height);
            
            int idx = (y * GRID_SIZE + x) * 6;
            // Set color for all 6 vertices of this cell
            grid_vertices_[idx + 0].color = color;
            grid_vertices_[idx + 1].color = color;
            grid_vertices_[idx + 2].color = color;
            grid_vertices_[idx + 3].color = color;
            grid_vertices_[idx + 4].color = color;
            grid_vertices_[idx + 5].color = color;
        }
    }
    
    // Single draw call for entire grid (much faster than 10000 individual draws)
    window_.draw(grid_vertices_);
    
    // Draw grid border
    sf::RectangleShape border(sf::Vector2f(GRID_DISPLAY_SIZE, GRID_DISPLAY_SIZE));
    border.setPosition(sf::Vector2f(10, 10));
    border.setFillColor(sf::Color::Transparent);
    border.setOutlineColor(sf::Color(80, 80, 85));  // Subtle border for dark mode
    border.setOutlineThickness(2);
    window_.draw(border);
}

void GUI::drawLegend() {
    float legend_x = 20;
    float legend_y = GRID_DISPLAY_SIZE + 20;
    float box_size = 20;
    float spacing = 10;
    
    // Legend items: height value, color, label
    struct LegendItem {
        int height;
        const char* label;
    };
    
    LegendItem items[] = {
        {0, "Empty (0)"},
        {1, "1 grain"},
        {2, "2 grains"},
        {3, "3 grains"},
        {4, "4+ (toppling)"}
    };
    
    for (int i = 0; i < 5; ++i) {
        float item_x = legend_x + i * 150;
        
        // Color box
        sf::RectangleShape box(sf::Vector2f(box_size, box_size));
        box.setPosition(sf::Vector2f(item_x, legend_y));
        box.setFillColor(getColorForHeight(items[i].height));
        box.setOutlineColor(sf::Color(100, 100, 100));
        box.setOutlineThickness(1);
        window_.draw(box);
        
        // Label
        if (font_loaded_) {
            sf::Text label(font_, items[i].label, 14);
            label.setFillColor(sf::Color::White);
            label.setPosition(sf::Vector2f(item_x + box_size + 8, legend_y + 2));
            window_.draw(label);
        }
    }
}

void GUI::drawButtons() {
    window_.draw(start_button_);
    window_.draw(pause_button_);
    window_.draw(reset_button_);
    
    // Draw button labels - position relative to button positions
    if (font_loaded_) {
        float button_y = WINDOW_HEIGHT - BUTTON_HEIGHT - 20;
        float label_y = button_y + 13;
        
        sf::Text start_text(font_, "Start", 24);
        start_text.setFillColor(sf::Color::White);
        start_text.setPosition(sf::Vector2f(BUTTON_MARGIN + 38, label_y));
        window_.draw(start_text);
        
        // Show "Resume" when paused, "Pause" otherwise
        std::string pause_label = paused_ ? "Resume" : "Pause";
        sf::Text pause_text(font_, pause_label, 24);
        pause_text.setFillColor(sf::Color::White);
        float pause_x = paused_ ? (BUTTON_MARGIN + BUTTON_WIDTH + 20 + 22) : (BUTTON_MARGIN + BUTTON_WIDTH + 20 + 32);
        pause_text.setPosition(sf::Vector2f(pause_x, label_y));
        window_.draw(pause_text);
        
        sf::Text reset_text(font_, "Reset", 24);
        reset_text.setFillColor(sf::Color::White);
        reset_text.setPosition(sf::Vector2f(static_cast<float>(BUTTON_MARGIN + 2 * (BUTTON_WIDTH + 20) + 35), label_y));
        window_.draw(reset_text);
    }
}

void GUI::drawSpeedSlider() {
    // Draw slider track
    window_.draw(slider_track_);
    
    // Calculate handle position based on current speed (logarithmic scale)
    float log_min = std::log10(static_cast<float>(MIN_SPEED));
    float log_max = std::log10(static_cast<float>(MAX_SPEED));
    float log_speed = std::log10(static_cast<float>(steps_per_second_));
    float ratio = (log_speed - log_min) / (log_max - log_min);
    
    float handle_x = slider_track_.getPosition().x + ratio * SLIDER_WIDTH - 8;
    float handle_y = slider_track_.getPosition().y - 6;
    slider_handle_.setPosition(sf::Vector2f(handle_x, handle_y));
    window_.draw(slider_handle_);
    
    // Draw label and value
    if (font_loaded_) {
        sf::Text speed_label(font_, "Speed:", 18);
        speed_label.setFillColor(sf::Color::White);
        speed_label.setPosition(sf::Vector2f(slider_track_.getPosition().x, slider_track_.getPosition().y - 28));
        window_.draw(speed_label);
        
        sf::Text speed_value(font_, std::to_string(steps_per_second_) + " steps/sec", 16);
        speed_value.setFillColor(sf::Color::White);
        speed_value.setPosition(sf::Vector2f(slider_track_.getPosition().x + SLIDER_WIDTH + 15, slider_track_.getPosition().y - 5));
        window_.draw(speed_value);
    }
}

void GUI::drawPowerLawPlot() {
    const auto& histogram = sandpile_->getAvalancheHistogram();
    
    // Plot area
    float plot_x = GRID_DISPLAY_SIZE + 25;
    float plot_y = 10;
    
    // Draw title above plot
    if (font_loaded_) {
        sf::Text title(font_, "Avalanche Size Distribution", 20);
        title.setFillColor(sf::Color::White);
        title.setPosition(sf::Vector2f(plot_x + PLOT_WIDTH / 2 - 120, plot_y));
        window_.draw(title);
    }
    
    // Adjust plot position to be below title
    float chart_y = plot_y + PLOT_TITLE_HEIGHT;
    float chart_height = PLOT_HEIGHT - PLOT_TITLE_HEIGHT;
    
    // Draw plot background
    sf::RectangleShape plot_bg(sf::Vector2f(PLOT_WIDTH, chart_height));
    plot_bg.setPosition(sf::Vector2f(plot_x, chart_y));
    plot_bg.setFillColor(sf::Color(45, 45, 50));  // Dark plot background
    plot_bg.setOutlineColor(sf::Color(100, 100, 100));
    plot_bg.setOutlineThickness(2);
    window_.draw(plot_bg);
    
    // Find max values for scaling (linear scale)
    int max_size = 1;
    int max_count = 1;
    for (const auto& [size, count] : histogram) {
        if (size > max_size) max_size = size;
        if (count > max_count) max_count = count;
    }
    
    // Add some padding to max values
    max_size = static_cast<int>(max_size * 1.1f) + 1;
    max_count = static_cast<int>(max_count * 1.1f) + 1;
    
    // Draw axes
    float axis_x = plot_x + 70;
    float axis_y = chart_y + chart_height - 50;
    float axis_width = PLOT_WIDTH - 90;
    float axis_height = chart_height - 80;
    
    // X axis
    sf::RectangleShape x_axis(sf::Vector2f(axis_width, 2));
    x_axis.setPosition(sf::Vector2f(axis_x, axis_y));
    x_axis.setFillColor(sf::Color(180, 180, 180));
    window_.draw(x_axis);
    
    // Y axis
    sf::RectangleShape y_axis(sf::Vector2f(2, axis_height));
    y_axis.setPosition(sf::Vector2f(axis_x, axis_y - axis_height));
    y_axis.setFillColor(sf::Color(180, 180, 180));
    window_.draw(y_axis);
    
    // Draw grid lines and tick marks
    int num_ticks = 5;
    sf::Color gridColor(80, 80, 85);  // Dark gray for grid lines
    
    for (int i = 0; i <= num_ticks; ++i) {
        float ratio = static_cast<float>(i) / num_ticks;
        
        // Vertical grid lines
        float x_pos = axis_x + ratio * axis_width;
        sf::RectangleShape v_grid(sf::Vector2f(1, axis_height));
        v_grid.setPosition(sf::Vector2f(x_pos, axis_y - axis_height));
        v_grid.setFillColor(gridColor);
        window_.draw(v_grid);
        
        // Horizontal grid lines
        float y_pos = axis_y - ratio * axis_height;
        sf::RectangleShape h_grid(sf::Vector2f(axis_width, 1));
        h_grid.setPosition(sf::Vector2f(axis_x, y_pos));
        h_grid.setFillColor(gridColor);
        window_.draw(h_grid);
        
        // X-axis tick labels (actual avalanche sizes)
        if (font_loaded_) {
            int tick_val = static_cast<int>(ratio * max_size);
            sf::Text tick_label(font_, std::to_string(tick_val), 11);
            tick_label.setFillColor(sf::Color(200, 200, 200));
            tick_label.setPosition(sf::Vector2f(x_pos - 12, axis_y + 8));
            window_.draw(tick_label);
        }
        
        // Y-axis tick labels (actual counts)
        if (font_loaded_) {
            int tick_val = static_cast<int>(ratio * max_count);
            sf::Text tick_label(font_, std::to_string(tick_val), 11);
            tick_label.setFillColor(sf::Color(200, 200, 200));
            tick_label.setPosition(sf::Vector2f(axis_x - 45, y_pos - 7));
            window_.draw(tick_label);
        }
    }
    
    // Axis labels
    if (font_loaded_) {
        sf::Text x_label(font_, "Avalanche Size (cells toppled)", 13);
        x_label.setFillColor(sf::Color::White);
        x_label.setPosition(sf::Vector2f(axis_x + axis_width / 2 - 100, axis_y + 28));
        window_.draw(x_label);
        
        sf::Text y_label(font_, "Frequency", 13);
        y_label.setFillColor(sf::Color::White);
        y_label.setPosition(sf::Vector2f(axis_x - 60, axis_y - axis_height - 22));
        window_.draw(y_label);
    }
    
    // Plot data points (linear scale)
    sf::CircleShape dot(4);
    dot.setFillColor(sf::Color(100, 180, 255));  // Brighter blue for dark mode
    
    // Reset tooltip state
    show_tooltip_ = false;
    float mouse_x = static_cast<float>(mouse_position_.x);
    float mouse_y = static_cast<float>(mouse_position_.y);
    
    for (const auto& [size, count] : histogram) {
        if (size > 0 && count > 0) {
            float x = axis_x + (static_cast<float>(size) / max_size) * axis_width;
            float y = axis_y - (static_cast<float>(count) / max_count) * axis_height;
            
            dot.setPosition(sf::Vector2f(x - 4, y - 4));
            window_.draw(dot);
            
            // Check if mouse is hovering over this dot (within 8 pixel radius)
            float dx = mouse_x - x;
            float dy = mouse_y - y;
            float distance = std::sqrt(dx * dx + dy * dy);
            if (distance < 8.0f) {
                show_tooltip_ = true;
                tooltip_size_ = size;
                tooltip_count_ = count;
                tooltip_position_ = sf::Vector2f(x, y);
            }
        }
    }
    
    // Draw tooltip if hovering over a dot
    if (show_tooltip_ && font_loaded_) {
        std::string tooltip_text = std::to_string(tooltip_count_) + " avalanche" + 
                                   (tooltip_count_ == 1 ? "" : "s") + 
                                   " caused\n" + std::to_string(tooltip_size_) + " topple" +
                                   (tooltip_size_ == 1 ? "" : "s");
        
        sf::Text tooltip(font_, tooltip_text, 14);
        tooltip.setFillColor(sf::Color::White);
        
        // Get text bounds for background sizing
        sf::FloatRect text_bounds = tooltip.getLocalBounds();
        float padding = 8.0f;
        float tooltip_width = text_bounds.size.x + padding * 2;
        float tooltip_height = text_bounds.size.y + padding * 2 + 10; // Extra for line break
        
        // Position tooltip above and to the right of the dot
        float tx = tooltip_position_.x + 12;
        float ty = tooltip_position_.y - tooltip_height - 5;
        
        // Keep tooltip within window bounds
        if (tx + tooltip_width > WINDOW_WIDTH - 10) {
            tx = tooltip_position_.x - tooltip_width - 12;
        }
        if (ty < 10) {
            ty = tooltip_position_.y + 15;
        }
        
        // Draw tooltip background
        sf::RectangleShape tooltip_bg(sf::Vector2f(tooltip_width, tooltip_height));
        tooltip_bg.setPosition(sf::Vector2f(tx, ty));
        tooltip_bg.setFillColor(sf::Color(60, 60, 65, 240));
        tooltip_bg.setOutlineColor(sf::Color(120, 120, 130));
        tooltip_bg.setOutlineThickness(1);
        window_.draw(tooltip_bg);
        
        // Draw tooltip text
        tooltip.setPosition(sf::Vector2f(tx + padding, ty + padding - 2));
        window_.draw(tooltip);
    }
    
    // Draw statistics at bottom-right of window
    if (font_loaded_) {
        // Find the largest avalanche (most topples)
        int largest_avalanche = 0;
        for (const auto& [size, count] : histogram) {
            if (size > largest_avalanche) {
                largest_avalanche = size;
            }
        }
        
        std::stringstream ss;
        ss << "Total drops: " << sandpile_->getTotalDrops() << "  |  ";
        ss << "Avalanches: " << histogram.size() << " sizes  |  ";
        ss << "Largest: " << largest_avalanche << " topples";
        
        sf::Text stats(font_, ss.str(), 16);
        stats.setFillColor(sf::Color::White);
        // Position at bottom-right
        float stats_x = WINDOW_WIDTH - 480;
        float stats_y = WINDOW_HEIGHT - 30;
        stats.setPosition(sf::Vector2f(stats_x, stats_y));
        window_.draw(stats);
    }
}

sf::Color GUI::getColorForHeight(int height) const {
    // Use lookup table for O(1) access (heights 0-3, 4+ all map to index 4)
    if (height >= 4) return color_table_[4];
    return color_table_[height];
}
