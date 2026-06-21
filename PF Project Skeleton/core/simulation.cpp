#include "simulation.h"
#include "simulation_state.h"
#include "trains.h"
#include "switches.h"
#include "io.h"
#include <iostream>
#include <cstdlib>
#include <ctime>

// ============================================================================
// SIMULATION.CPP - 7-Phase Tick System
// ============================================================================

// ----------------------------------------------------------------------------
// PRINT GRID TO TERMINAL
// ----------------------------------------------------------------------------
static void printGridToTerminal() {
    std::cout << "\n========== Tick: " << g_currentTick << " ==========\n";
    
    // Create a copy of grid for printing (with trains overlaid)
    char display[GRID_MAX_HEIGHT][GRID_MAX_WIDTH];
    for (int y = 0; y < g_gridHeight; ++y) {
        for (int x = 0; x < g_gridWidth; ++x) {
            display[y][x] = g_grid[y][x];
        }
    }
    
    // Overlay trains on the display grid
    for (int i = 0; i < g_trainCount; ++i) {
        const Train& t = g_trains[i];
        if (t.spawned && t.state != TRAIN_CRASHED && t.state != TRAIN_ARRIVED) {
            if (t.y >= 0 && t.y < g_gridHeight && t.x >= 0 && t.x < g_gridWidth) {
                display[t.y][t.x] = '0' + (t.id % 10);  // Show train ID
            }
        }
    }
    
    // Print the grid
    for (int y = 0; y < g_gridHeight; ++y) {
        for (int x = 0; x < g_gridWidth; ++x) {
            char c = display[y][x];
            if (c == '\0' || c == ' ') c = '.';
            std::cout << c;
        }
        std::cout << "\n";
    }
    
    // Print train status
    std::cout << "\nTrain Status:\n";
    for (int i = 0; i < g_trainCount; ++i) {
        const Train& t = g_trains[i];
        if (t.spawned) {
            const char* stateStr = "IDLE";
            if (t.state == TRAIN_MOVING) stateStr = "MOVING";
            else if (t.state == TRAIN_CRASHED) stateStr = "CRASHED";
            else if (t.state == TRAIN_ARRIVED) stateStr = "ARRIVED";
            
            const char* dirStr = "N";
            if (t.direction == DIR_EAST) dirStr = "E";
            else if (t.direction == DIR_SOUTH) dirStr = "S";
            else if (t.direction == DIR_WEST) dirStr = "W";
            
            std::cout << "Train " << t.id << " at (" << t.x << "," << t.y << ") moving " 
                     << dirStr << " [" << stateStr << "]\n";
        }
    }
    std::cout << "======================================\n";
}

// ----------------------------------------------------------------------------
// INITIALIZE SIMULATION
// ----------------------------------------------------------------------------
void initializeSimulation() {
    std::cout << "Simulation initialized\n";
    std::cout << "Grid: " << g_gridWidth << "x" << g_gridHeight << "\n";
    std::cout << "Scheduled trains: " << g_scheduleCount << "\n";
}

// ----------------------------------------------------------------------------
// SIMULATE ONE TICK - 7-Phase System
// ----------------------------------------------------------------------------
void simulateOneTick() {
    // PHASE 1: Spawn (before incrementing tick, so tick 0 trains can spawn)
    spawnTrainsForTick();
    
    g_currentTick++;
    
    // PHASE 2: Route Determination
    determineAllRoutes();
    
    // PHASE 3: Counter Update
    updateSwitchCounters();
    
    // PHASE 4: Flip Queue
    queueSwitchFlips();
    
    // PHASE 5: Movement & Collision Detection
    detectCollisions();
    moveAllTrains();
    
    // Apply deferred flips AFTER movement
    applyDeferredFlips();
    
    // PHASE 6: Arrivals
    checkArrivals();
    
    // PHASE 7: Terminal Output
    printGridToTerminal();
    
    // Additional updates
    updateEmergencyHalt();
    updateSignalLights();
    
    // Logging
    logTrainTrace();
    logSwitchState();
    logSignalState();
}

// ----------------------------------------------------------------------------
// CHECK IF SIMULATION IS COMPLETE
// ----------------------------------------------------------------------------
bool isSimulationComplete() {
    // Simulation is complete when all trains have either arrived or crashed
    int activeTrains = 0;
    for (int i = 0; i < g_trainCount; ++i) {
        if (g_trains[i].spawned && g_trains[i].state == TRAIN_MOVING) {
            activeTrains++;
        }
    }
    
    // Also check if there are more trains to spawn
    bool moreToSpawn = false;
    for (int i = 0; i < g_scheduleCount; ++i) {
        if (g_trainSchedule[i].tick >= g_currentTick) {
            moreToSpawn = true;
            break;
        }
    }
    
    // If simulation has been running too long with active trains, declare deadlock
    if (activeTrains > 0 && g_currentTick > 200 && !moreToSpawn) {
        std::cout << "\n=== DEADLOCK DETECTED ===";
        std::cout << "\nSimulation incomplete after " << g_currentTick << " ticks.";
        std::cout << "\nTrains still moving: " << activeTrains;
        std::cout << "\nThese trains appear to be stuck in a deadlock situation.\n";
        return true; // Force completion
    }
    
    // Complete if no active trains and no more to spawn
    return (activeTrains == 0 && !moreToSpawn && g_trainCount > 0);
}
