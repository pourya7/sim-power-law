#pragma once
#include "Sandpile.h"
#include <SFML/Graphics.hpp>
#include <memory>
#include <chrono>
#include <array>

class GUI {
public:
    GUI();
    void run();
    
private:
    void handleEvents();
    void update();
    void render();
    
    void drawGrid();
    void drawLegend();
    void drawButtons();
    void drawSpeedSlider();
    void drawPowerLawPlot();
    
    sf::Color getColorForHeight(int height) const;
    void initColorTable();
    
    // Window
    sf::RenderWindow window_;
    
    // Sandpile simulation
    std::unique_ptr<Sandpile> sandpile_;
    
    // State
    bool running_;
    bool paused_;
    
    // GUI elements
    sf::Font font_;
    bool font_loaded_;
    
    // Button rectangles
    sf::RectangleShape start_button_;
    sf::RectangleShape pause_button_;
    sf::RectangleShape reset_button_;
    
    // Speed slider
    sf::RectangleShape slider_track_;
    sf::RectangleShape slider_handle_;
    bool dragging_slider_;
    
    // Tooltip for plot
    sf::Vector2i mouse_position_;
    bool show_tooltip_;
    int tooltip_size_;
    int tooltip_count_;
    sf::Vector2f tooltip_position_;
    
    // Optimized grid rendering with vertex array
    sf::VertexArray grid_vertices_;
    std::array<sf::Color, 5> color_table_;  // Pre-computed colors for heights 0-4+

    // Layout constants
    static constexpr int GRID_SIZE = 100;
    static constexpr int GRID_CELL_SIZE = 15;
    static constexpr int GRID_DISPLAY_SIZE = GRID_SIZE * GRID_CELL_SIZE;
    static constexpr int BUTTON_WIDTH = 140;
    static constexpr int BUTTON_HEIGHT = 55;
    static constexpr int BUTTON_MARGIN = 20;
    static constexpr int PLOT_WIDTH = 750;
    static constexpr int PLOT_HEIGHT = 700;
    static constexpr int PLOT_TITLE_HEIGHT = 30;
    static constexpr int SLIDER_WIDTH = 300;
    static constexpr int SLIDER_HEIGHT = 20;
    static constexpr int LEGEND_HEIGHT = 80;
    static constexpr int WINDOW_WIDTH = GRID_DISPLAY_SIZE + PLOT_WIDTH + 50;
    static constexpr int WINDOW_HEIGHT = GRID_DISPLAY_SIZE + LEGEND_HEIGHT + 100;
    
    // Simulation speed (steps per second, 1-100000)
    int steps_per_second_;
    static constexpr int MIN_SPEED = 1;
    static constexpr int MAX_SPEED = 100000;
    
    // Time tracking for precise stepping
    std::chrono::steady_clock::time_point last_step_time_;
    double accumulated_time_;
};
