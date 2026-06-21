#include "io.h"
#include "simulation_state.h"
#include "grid.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <cstring>
#include <cstdio>
#include <cstdlib>

// ============================================================================
// IO.CPP - Level I/O and logging
// ============================================================================

static std::string g_levelName = "";
static int g_seed = 0;

// ----------------------------------------------------------------------------
// LOAD LEVEL FILE
// ----------------------------------------------------------------------------
// Load a .lvl file into global state.
// ----------------------------------------------------------------------------
bool loadLevelFile() {
    const char* levelPath = std::getenv("LEVEL_FILE");
    if (!levelPath) {
        levelPath = "data/levels/complex_network.lvl";
    }

    std::ifstream file(levelPath);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open level file: " << levelPath << std::endl;
        return false;
    }

    std::string line;
    enum Section { NONE, MAP, SWITCHES, TRAINS };
    Section currentSection = NONE;
    int mapRow = 0;

    while (std::getline(file, line)) {
        // Remove trailing whitespace
        while (!line.empty() && (line.back() == ' ' || line.back() == '\r' || line.back() == '\n')) {
            line.pop_back();
        }

        if (line.empty() && currentSection != MAP) continue;

        // Parse sections
        if (line.find("NAME:") == 0) {
            g_levelName = line.substr(5);
            while (!g_levelName.empty() && g_levelName[0] == ' ') g_levelName.erase(0, 1);
            std::cout << "Loading level: " << g_levelName << std::endl;
        }
        else if (line.find("ROWS:") == 0) {
            g_gridHeight = std::atoi(line.substr(5).c_str());
        }
        else if (line.find("COLS:") == 0) {
            g_gridWidth = std::atoi(line.substr(5).c_str());
        }
        else if (line.find("SEED:") == 0) {
            g_seed = std::atoi(line.substr(5).c_str());
            std::srand(g_seed);
        }
        else if (line.find("WEATHER:") == 0) {
            std::string weather = line.substr(8);
            while (!weather.empty() && weather[0] == ' ') weather.erase(0, 1);
            if (weather == "RAIN") g_weatherType = WEATHER_RAIN;
            else g_weatherType = WEATHER_CLEAR;
        }
        else if (line.find("MAP:") == 0) {
            currentSection = MAP;
            mapRow = 0;
        }
        else if (line.find("SWITCHES:") == 0) {
            currentSection = SWITCHES;
        }
        else if (line.find("TRAINS:") == 0) {
            currentSection = TRAINS;
        }
        else {
            // Parse section content
            if (currentSection == MAP) {
                if (mapRow < GRID_MAX_HEIGHT) {
                    for (size_t col = 0; col < line.length() && col < GRID_MAX_WIDTH; ++col) {
                        g_grid[mapRow][col] = line[col];
                        
                        // Track spawn points
                        if (line[col] == 'S' && g_spawnCount < MAX_SPAWN_POINTS) {
                            g_spawnX[g_spawnCount] = col;
                            g_spawnY[g_spawnCount] = mapRow;
                            g_spawnCount++;
                        }
                        
                        // Track destination points
                        if (line[col] == 'D' && g_destCount < MAX_DESTINATIONS) {
                            g_destX[g_destCount] = col;
                            g_destY[g_destCount] = mapRow;
                            g_destCount++;
                        }
                    }
                    // Fill remaining columns with spaces
                    for (size_t col = line.length(); col < GRID_MAX_WIDTH; ++col) {
                        g_grid[mapRow][col] = ' ';
                    }
                    mapRow++;
                }
            }
            else if (currentSection == SWITCHES) {
                // Parse: <Letter> <Mode> <Init> <K_UP> <K_RIGHT> <K_DOWN> <K_LEFT> <State0> <State1>
                std::istringstream iss(line);
                char letter;
                std::string mode;
                int init, k_up, k_right, k_down, k_left;
                std::string state0, state1;
                
                if (iss >> letter >> mode >> init >> k_up >> k_right >> k_down >> k_left >> state0 >> state1) {
                    if (letter >= 'A' && letter <= 'Z') {
                        int idx = letter - 'A';
                        g_switches[idx].letter = letter;
                        g_switches[idx].isGlobal = (mode == "GLOBAL");
                        g_switches[idx].currentState = init;
                        g_switches[idx].kValues[DIR_NORTH] = k_up;
                        g_switches[idx].kValues[DIR_EAST] = k_right;
                        g_switches[idx].kValues[DIR_SOUTH] = k_down;
                        g_switches[idx].kValues[DIR_WEST] = k_left;
                        g_switches[idx].globalCounter = 0;
                        for (int i = 0; i < 4; ++i) g_switches[idx].counters[i] = 0;
                        g_switches[idx].pendingFlip = false;
                        
                        std::strncpy(g_switches[idx].state0Name, state0.c_str(), 19);
                        g_switches[idx].state0Name[19] = '\0';
                        std::strncpy(g_switches[idx].state1Name, state1.c_str(), 19);
                        g_switches[idx].state1Name[19] = '\0';
                        
                        g_switchCount++;
                    }
                }
            }
            else if (currentSection == TRAINS) {
                // Parse: <tick> <x> <y> <direction> <color>
                std::istringstream iss(line);
                int tick, x, y, dir, color;
                
                if (iss >> tick >> x >> y >> dir >> color) {
                    if (g_scheduleCount < MAX_TRAINS) {
                        g_trainSchedule[g_scheduleCount].tick = tick;
                        g_trainSchedule[g_scheduleCount].x = x;
                        g_trainSchedule[g_scheduleCount].y = y;
                        g_trainSchedule[g_scheduleCount].direction = dir;
                        g_trainSchedule[g_scheduleCount].colorIndex = color;
                        g_scheduleCount++;
                    }
                }
            }
        }
    }

    file.close();
    
    std::cout << "Level loaded: " << g_gridWidth << "x" << g_gridHeight << std::endl;
    std::cout << "Spawn points: " << g_spawnCount << std::endl;
    std::cout << "Destinations: " << g_destCount << std::endl;
    std::cout << "Switches: " << g_switchCount << std::endl;
    std::cout << "Scheduled trains: " << g_scheduleCount << std::endl;
    
    return true;
}

// ----------------------------------------------------------------------------
// INITIALIZE LOG FILES
// ----------------------------------------------------------------------------
// Create/clear CSV logs with headers.
// ----------------------------------------------------------------------------
void initializeLogFiles() {
    // Ensure output directory exists (portable via system call)
    std::system("mkdir -p out");

    // Create/overwrite CSV files with headers
    {
        std::ofstream f("out/trace.csv", std::ios::trunc);
        if (f.is_open()) {
            f << "tick,train_id,x,y,direction,state\n";
            f.close();
        }
    }

    {
        std::ofstream f("out/switches.csv", std::ios::trunc);
        if (f.is_open()) {
            f << "tick,switch_id,mode,state\n";
            f.close();
        }
    }

    {
        std::ofstream f("out/signals.csv", std::ios::trunc);
        if (f.is_open()) {
            f << "tick,switch_id,signal_color\n";
            f.close();
        }
    }

    // Clear metrics file
    {
        std::ofstream f("out/metrics.txt", std::ios::trunc);
        if (f.is_open()) {
            f << "# Metrics will be written here after simulation runs\n";
            f.close();
        }
    }

}

// ----------------------------------------------------------------------------
// LOG TRAIN TRACE
// ----------------------------------------------------------------------------
// Append tick, train id, position, direction, state to trace.csv.
// ----------------------------------------------------------------------------
void logTrainTrace() {
    std::ofstream trace("out/trace.csv", std::ios::app);
    for (int i = 0; i < g_trainCount; ++i) {
        const Train& t = g_trains[i];
        if (t.spawned) {
            const char* stateStr = "IDLE";
            if (t.state == TRAIN_MOVING) stateStr = "MOVING";
            else if (t.state == TRAIN_CRASHED) stateStr = "CRASHED";
            else if (t.state == TRAIN_ARRIVED) stateStr = "ARRIVED";
            
            trace << g_currentTick << "," << t.id << "," << t.x << "," << t.y << ","
                  << t.direction << "," << stateStr << "\n";
        }
    }
    trace.close();
}

// ----------------------------------------------------------------------------
// LOG SWITCH STATE
// ----------------------------------------------------------------------------
// Append tick, switch id/mode/state to switches.csv.
// ----------------------------------------------------------------------------
void logSwitchState() {
    std::ofstream switches("out/switches.csv", std::ios::app);
    for (int i = 0; i < 26; ++i) {
        if (g_switches[i].letter >= 'A' && g_switches[i].letter <= 'Z') {
            switches << g_currentTick << "," << g_switches[i].letter << ","
                     << (g_switches[i].isGlobal ? "GLOBAL" : "PER_DIR") << ","
                     << g_switches[i].currentState << "\n";
        }
    }
    switches.close();
}

// ----------------------------------------------------------------------------
// LOG SIGNAL STATE
// ----------------------------------------------------------------------------
// Append tick, switch id, signal color to signals.csv.
// ----------------------------------------------------------------------------
void logSignalState() {
    // Will be populated when signal logic is implemented
}

// ----------------------------------------------------------------------------
// WRITE FINAL METRICS
// ----------------------------------------------------------------------------
// Write summary metrics to metrics.txt.
// ----------------------------------------------------------------------------
void writeMetrics() {
    std::ofstream f("out/metrics.txt", std::ios::app);
    if (!f.is_open()) return;
    
    f << "=== SWITCHBACK RAILS SIMULATION METRICS ===\n\n";
    f << "Total Ticks: " << g_currentTick << "\n\n";
    
    f << "--- Train Statistics ---\n";
    f << "Trains Delivered: " << g_trainsDelivered << "\n";
    f << "Trains Crashed: " << g_trainsCrashed << "\n";
    f << "Total Scheduled: " << g_scheduleCount << "\n";
    
    if (g_trainCount > 0) {
        f << "Average Wait Time: " << (g_totalWaitTicks / g_trainCount) << " ticks\n";
    }
    
    f << "\n--- Switch Statistics ---\n";
    f << "Total Switch Flips: " << g_switchFlips << "\n";
    f << "Signal Violations: " << g_signalViolations << "\n";
    
    f << "\n--- Efficiency Metrics ---\n";
    if (g_currentTick > 0) {
        int throughput = (g_trainsDelivered * 100) / g_currentTick;
        f << "Throughput: " << throughput << " trains per 100 ticks\n";
    }
    
    float successRate = 0.0f;
    if (g_scheduleCount > 0) {
        successRate = (100.0f * g_trainsDelivered) / g_scheduleCount;
    }
    f << "Success Rate: " << successRate << "%\n";
    f << "Weather: " << (g_weatherType == WEATHER_RAIN ? "RAIN" : "CLEAR") << "\n";
    f << "Grid: " << g_gridWidth << "x" << g_gridHeight << "\n";
    
    f.close();
    
    std::cout << "\n=== SIMULATION COMPLETE ===\n";
    std::cout << "Trains Delivered: " << g_trainsDelivered << "\n";
    std::cout << "Trains Crashed: " << g_trainsCrashed << "\n";
    std::cout << "Switch Flips: " << g_switchFlips << "\n";
    std::cout << "Success Rate: " << successRate << "%\n";
    std::cout << "Metrics written to out/metrics.txt\n";
}

