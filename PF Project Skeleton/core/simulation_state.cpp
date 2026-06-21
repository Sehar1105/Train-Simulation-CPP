#include "simulation_state.h"
#include <cstring>

// ============================================================================
// SIMULATION_STATE.CPP - Global state definitions
// ============================================================================

// ----------------------------------------------------------------------------
// GRID
// ----------------------------------------------------------------------------
char g_grid[GRID_MAX_HEIGHT][GRID_MAX_WIDTH];
int g_gridWidth = 0;
int g_gridHeight = 0;

// ----------------------------------------------------------------------------
// TRAINS
// ----------------------------------------------------------------------------
Train g_trains[MAX_TRAINS];
int g_trainCount = 0;

TrainSchedule g_trainSchedule[MAX_TRAINS];
int g_scheduleCount = 0;

// ----------------------------------------------------------------------------
// SWITCHES
// ----------------------------------------------------------------------------
SwitchData g_switches[MAX_SWITCHES];
int g_switchCount = 0;

// ----------------------------------------------------------------------------
// SPAWN AND DESTINATION POINTS
// ----------------------------------------------------------------------------
int g_spawnX[MAX_SPAWN_POINTS];
int g_spawnY[MAX_SPAWN_POINTS];
int g_spawnCount = 0;

int g_destX[MAX_DESTINATIONS];
int g_destY[MAX_DESTINATIONS];
int g_destCount = 0;

// ----------------------------------------------------------------------------
// SIMULATION PARAMETERS
// ----------------------------------------------------------------------------
int g_currentTick = 0;
bool g_simulationRunning = false;
int g_weatherType = WEATHER_CLEAR;

// ----------------------------------------------------------------------------
// METRICS
// ----------------------------------------------------------------------------
int g_trainsDelivered = 0;
int g_trainsCrashed = 0;
int g_switchFlips = 0;
int g_totalWaitTicks = 0;
int g_signalViolations = 0;

// ----------------------------------------------------------------------------
// EMERGENCY HALT
// ----------------------------------------------------------------------------
bool g_emergencyHaltActive = false;
int g_emergencyHaltTimer = 0;
int g_emergencyHaltX = 0;
int g_emergencyHaltY = 0;
int g_emergencyHaltRadius = 0;

// ============================================================================
// INITIALIZE SIMULATION STATE
// ============================================================================
// ----------------------------------------------------------------------------
// Resets all global simulation state.
// ----------------------------------------------------------------------------
// Called before loading a new level.
// ----------------------------------------------------------------------------
void initializeSimulationState() {
    // Clear grid
    std::memset(g_grid, 0, sizeof(g_grid));
    g_gridWidth = 0;
    g_gridHeight = 0;

    // Clear trains
    std::memset(g_trains, 0, sizeof(g_trains));
    g_trainCount = 0;
    
    std::memset(g_trainSchedule, 0, sizeof(g_trainSchedule));
    g_scheduleCount = 0;

    // Clear switches
    std::memset(g_switches, 0, sizeof(g_switches));
    g_switchCount = 0;

    // Clear spawn/destination points
    std::memset(g_spawnX, 0, sizeof(g_spawnX));
    std::memset(g_spawnY, 0, sizeof(g_spawnY));
    g_spawnCount = 0;

    std::memset(g_destX, 0, sizeof(g_destX));
    std::memset(g_destY, 0, sizeof(g_destY));
    g_destCount = 0;

    // Reset simulation parameters
    g_currentTick = 0;
    g_simulationRunning = false;
    g_weatherType = WEATHER_CLEAR;

    // Reset metrics
    g_trainsDelivered = 0;
    g_trainsCrashed = 0;
    g_switchFlips = 0;
    g_totalWaitTicks = 0;
    g_signalViolations = 0;

    // Reset emergency halt
    g_emergencyHaltActive = false;
    g_emergencyHaltTimer = 0;
    g_emergencyHaltX = 0;
    g_emergencyHaltY = 0;
    g_emergencyHaltRadius = 0;
}

