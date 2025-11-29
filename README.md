# Sandpile Avalanche Simulation

A C++ implementation of the Abelian Sandpile Model demonstrating self-organized criticality and power-law distribution behavior.

## Overview

This simulation creates a 200x200 grid where grains of sand are dropped randomly. When a cell accumulates 4 or more grains, it "topples," distributing grains to its four neighbors (left, right, top, bottom). This creates avalanches of varying sizes that follow a power-law distribution.

## Features

- **Interactive GUI** with SFML graphics library
- **200x200 grid visualization** with color-coded heights (0-4+ grains)
- **Real-time controls**: Start, Pause, and Reset buttons
- **Power-law plot**: Log-log plot showing avalanche size distribution
- **Self-organized criticality**: Demonstrates emergent complex behavior from simple rules

## Physics Background

The Abelian Sandpile Model is a cellular automaton that exhibits:
- **Self-organized criticality**: The system naturally evolves to a critical state
- **Power-law distribution**: Avalanche sizes follow P(s) ∝ s^(-τ) where τ ≈ 1.3
- **Scale invariance**: No characteristic avalanche size

## Requirements

- C++17 compiler (GCC, Clang, or MSVC)
- CMake 3.10 or higher
- SFML 2.5 or higher

## Building on Windows

### Install SFML

1. **Using vcpkg** (recommended):
```powershell
# Install vcpkg if you haven't already
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat
.\vcpkg integrate install

# Install SFML
.\vcpkg install sfml:x64-windows
```

2. **Or download pre-built binaries** from [SFML Downloads](https://www.sfml-dev.org/download.php)

### Build the Project

```powershell
# Create build directory
mkdir build
cd build

# Configure with CMake (using vcpkg)
cmake .. -DCMAKE_TOOLCHAIN_FILE=[path-to-vcpkg]/scripts/buildsystems/vcpkg.cmake

# Or if using manual SFML installation
cmake .. -DSFML_DIR="C:/path/to/SFML/lib/cmake/SFML"

# Build
cmake --build . --config Release
```

## Building on Linux

```bash
# Install SFML
sudo apt-get install libsfml-dev  # Ubuntu/Debian
# or
sudo dnf install SFML-devel       # Fedora

# Build
mkdir build && cd build
cmake ..
make
```

## Building on macOS

```bash
# Install SFML
brew install sfml

# Build
mkdir build && cd build
cmake ..
make
```

## Running

After building, run the executable:

```powershell
# Windows
.\build\Release\sandpile_sim.exe

# Linux/macOS
./build/sandpile_sim
```

## How to Use

1. **Start**: Click the Start button to begin dropping grains
2. **Pause**: Click Pause to temporarily stop the simulation
3. **Reset**: Click Reset to clear the grid and statistics
4. **Observe**: Watch the grid evolve and the power-law distribution emerge in the plot

## Grid Colors

- **Light Yellow**: 0 grains
- **Yellow-Orange**: 1 grain
- **Orange**: 2 grains
- **Dark Orange**: 3 grains
- **Red**: 4+ grains (unstable, will topple)

## Implementation Details

- Grid size: 200x200 cells
- Toppling threshold: 4 grains
- Simulation speed: 10 grain drops per frame (60 FPS)
- Avalanche tracking: Records size of each avalanche
- Plot: Log-log scale showing frequency vs avalanche size

## Project Structure

```
power-law-sim/
├── CMakeLists.txt          # Build configuration
├── README.md               # This file
└── src/
    ├── main.cpp            # Entry point
    ├── Sandpile.h          # Sandpile model header
    ├── Sandpile.cpp        # Sandpile model implementation
    ├── GUI.h               # GUI interface header
    └── GUI.cpp             # GUI implementation with SFML
```

## Scientific References

- Bak, P., Tang, C., & Wiesenfeld, K. (1987). "Self-organized criticality: An explanation of the 1/f noise". Physical Review Letters.
- The model demonstrates how complex systems can evolve to a critical state without external tuning.

## License

This project is provided as-is for educational and research purposes.

## Troubleshooting

**Font not found**: If you see an error about arial.ttf, either:
- Update the font path in `GUI.cpp` to point to a valid font file
- The program will still work but button text won't display

**SFML not found**: Make sure SFML is properly installed and CMake can find it using the instructions above.
