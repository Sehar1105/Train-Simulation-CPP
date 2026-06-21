#ifndef SIMULATION_STATE_H
#define SIMULATION_STATE_H

// ============================================================================
// SIMULATION_STATE.H - Global constants and state
// ============================================================================
// Global constants and arrays used by the game.
// ============================================================================

// ----------------------------------------------------------------------------
// GRID CONSTANTS
// ----------------------------------------------------------------------------
const int GRID_MAX_WIDTH = 50;
const int GRID_MAX_HEIGHT = 50;

// ----------------------------------------------------------------------------
// TRAIN CONSTANTS
// ----------------------------------------------------------------------------
const int MAX_TRAINS = 100;
const int TRAIN_ID_NONE = -1;

// Directions: 0=North, 1=East, 2=South, 3=West
const int DIR_NORTH = 0;
const int DIR_EAST = 1;
const int DIR_SOUTH = 2;
const int DIR_WEST = 3;

// Train states
const int TRAIN_IDLE = 0;
const int TRAIN_MOVING = 1;
const int TRAIN_CRASHED = 2;
const int TRAIN_ARRIVED = 3;

// ----------------------------------------------------------------------------
// SWITCH CONSTANTS
// ----------------------------------------------------------------------------
const int MAX_SWITCHES = 26;  // A-Z
const int SWITCH_STRAIGHT = 0;
const int SWITCH_CURVED = 1;

// ----------------------------------------------------------------------------
// WEATHER CONSTANTS
// ----------------------------------------------------------------------------
const int WEATHER_CLEAR = 0;
const int WEATHER_RAIN = 1;

// ----------------------------------------------------------------------------
// SIGNAL CONSTANTS
// ----------------------------------------------------------------------------
const int SIGNAL_RED = 0;
const int SIGNAL_YELLOW = 1;
const int SIGNAL_GREEN = 2;

// ----------------------------------------------------------------------------
// GLOBAL STATE: GRID
// ----------------------------------------------------------------------------
extern char g_grid[GRID_MAX_HEIGHT][GRID_MAX_WIDTH];
extern int g_gridWidth;
extern int g_gridHeight;

// ----------------------------------------------------------------------------
// GLOBAL STATE: TRAINS
// ----------------------------------------------------------------------------
struct Train {
    int id;
    int x, y;
    int direction;
    int state;
    int destinationX, destinationY;
    int spawnTick;
    int colorIndex;
    int waitTicks;      // For safety buffer delays
    bool spawned;
};

extern Train g_trains[MAX_TRAINS];
extern int g_trainCount;

// Scheduled trains (not yet spawned)
struct TrainSchedule {
    int tick;
    int x, y;
    int direction;
    int colorIndex;
};

extern TrainSchedule g_trainSchedule[MAX_TRAINS];
extern int g_scheduleCount;

// ----------------------------------------------------------------------------
// GLOBAL STATE: SWITCHES (A-Z mapped to 0-25)
// ----------------------------------------------------------------------------
struct SwitchData {
    char letter;
    bool isGlobal;           // true = GLOBAL, false = PER_DIR
    int currentState;        // 0 or 1
    int kValues[4];          // K-values for UP, RIGHT, DOWN, LEFT
    int counters[4];         // Counters for each direction
    int globalCounter;       // For GLOBAL mode
    char state0Name[20];     // e.g., "LEFT", "STRAIGHT"
    char state1Name[20];     // e.g., "RIGHT", "TURN"
    bool pendingFlip;        // Deferred flip flag
};

extern SwitchData g_switches[MAX_SWITCHES];
extern int g_switchCount;

// ----------------------------------------------------------------------------
// GLOBAL STATE: SPAWN POINTS
// ----------------------------------------------------------------------------
const int MAX_SPAWN_POINTS = 20;
extern int g_spawnX[MAX_SPAWN_POINTS];
extern int g_spawnY[MAX_SPAWN_POINTS];
extern int g_spawnCount;

// ----------------------------------------------------------------------------
// GLOBAL STATE: DESTINATION POINTS
// ----------------------------------------------------------------------------
const int MAX_DESTINATIONS = 20;
extern int g_destX[MAX_DESTINATIONS];
extern int g_destY[MAX_DESTINATIONS];
extern int g_destCount;

// ----------------------------------------------------------------------------
// GLOBAL STATE: SIMULATION PARAMETERS
// ----------------------------------------------------------------------------
extern int g_currentTick;
extern bool g_simulationRunning;
extern int g_weatherType;

// ----------------------------------------------------------------------------
// GLOBAL STATE: METRICS
// ----------------------------------------------------------------------------
extern int g_trainsDelivered;
extern int g_trainsCrashed;
extern int g_switchFlips;
extern int g_totalWaitTicks;
extern int g_signalViolations;

// ----------------------------------------------------------------------------
// GLOBAL STATE: EMERGENCY HALT
// ----------------------------------------------------------------------------
extern bool g_emergencyHaltActive;
extern int g_emergencyHaltTimer;
extern int g_emergencyHaltX;
extern int g_emergencyHaltY;
extern int g_emergencyHaltRadius;

// ----------------------------------------------------------------------------
// INITIALIZATION FUNCTION
// ----------------------------------------------------------------------------
// Resets all state before loading a new level.
void initializeSimulationState();

#endif
