#include "switches.h"
#include "simulation_state.h"
#include "grid.h"
#include "io.h"
#include <iostream>

// ============================================================================
// SWITCHES.CPP - Switch management with deferred flips
// ============================================================================

// Track previous train positions to detect switch entries
static int g_prevTrainX[MAX_TRAINS];
static int g_prevTrainY[MAX_TRAINS];
static bool g_prevPosValid[MAX_TRAINS];

// ----------------------------------------------------------------------------
// GET SWITCH OUTPUT DIRECTION
// ----------------------------------------------------------------------------
int getSwitchOutputDirection(int switchIndex, int entryDir) {
    if (switchIndex < 0 || switchIndex >= 26) return entryDir;
    
    SwitchData& sw = g_switches[switchIndex];
    
    // State 0 typically = straight/default, State 1 = turn/alternate
    // This is simplified - real behavior depends on track layout
    if (sw.currentState == 0) {
        // Straight through
        return entryDir;
    } else {
        // Turn 90 degrees
        if (entryDir == DIR_NORTH) return DIR_EAST;
        if (entryDir == DIR_EAST) return DIR_SOUTH;
        if (entryDir == DIR_SOUTH) return DIR_WEST;
        if (entryDir == DIR_WEST) return DIR_NORTH;
    }
    
    return entryDir;
}

// ----------------------------------------------------------------------------
// UPDATE SWITCH COUNTERS (PHASE 3)
// ----------------------------------------------------------------------------
void updateSwitchCounters() {
    // For each train, check if it just entered a switch
    for (int i = 0; i < g_trainCount; ++i) {
        Train& t = g_trains[i];
        
        if (!t.spawned || t.state != TRAIN_MOVING) continue;
        
        char tile = g_grid[t.y][t.x];
        if (!isSwitchTile(tile)) {
            // Update previous position
            g_prevTrainX[i] = t.x;
            g_prevTrainY[i] = t.y;
            g_prevPosValid[i] = true;
            continue;
        }
        
        // Check if this is a new entry (not same position as before)
        bool isNewEntry = false;
        if (!g_prevPosValid[i] || g_prevTrainX[i] != t.x || g_prevTrainY[i] != t.y) {
            isNewEntry = true;
        }
        
        if (isNewEntry) {
            int switchIdx = getSwitchIndex(tile);
            if (switchIdx >= 0 && switchIdx < 26) {
                SwitchData& sw = g_switches[switchIdx];
                
                if (sw.isGlobal) {
                    // GLOBAL mode: increment global counter
                    sw.globalCounter++;
                    std::cout << "Switch " << sw.letter << " global counter: " << sw.globalCounter << "\n";
                } else {
                    // PER_DIR mode: increment direction-specific counter
                    int dir = t.direction;
                    if (dir >= 0 && dir < 4) {
                        sw.counters[dir]++;
                        std::cout << "Switch " << sw.letter << " dir " << dir << " counter: " << sw.counters[dir] << "\n";
                    }
                }
            }
        }
        
        // Update previous position
        g_prevTrainX[i] = t.x;
        g_prevTrainY[i] = t.y;
        g_prevPosValid[i] = true;
    }
}

// ----------------------------------------------------------------------------
// QUEUE SWITCH FLIPS (PHASE 4)
// ----------------------------------------------------------------------------
void queueSwitchFlips() {
    for (int i = 0; i < 26; ++i) {
        SwitchData& sw = g_switches[i];
        
        if (sw.letter < 'A' || sw.letter > 'Z') continue;
        
        if (sw.isGlobal) {
            // Check global counter against K-value
            int kValue = sw.kValues[0];  // GLOBAL uses first K-value
            if (sw.globalCounter >= kValue) {
                sw.pendingFlip = true;
                std::cout << "Switch " << sw.letter << " queued for flip (GLOBAL)\n";
            }
        } else {
            // PER_DIR: check each direction's counter
            for (int dir = 0; dir < 4; ++dir) {
                if (sw.counters[dir] >= sw.kValues[dir]) {
                    sw.pendingFlip = true;
                    std::cout << "Switch " << sw.letter << " queued for flip (PER_DIR dir " << dir << ")\n";
                    break;
                }
            }
        }
    }
}

// ----------------------------------------------------------------------------
// APPLY DEFERRED FLIPS (PHASE 4, after movement)
// ----------------------------------------------------------------------------
void applyDeferredFlips() {
    for (int i = 0; i < 26; ++i) {
        SwitchData& sw = g_switches[i];
        
        if (sw.pendingFlip) {
            // Flip state
            sw.currentState = 1 - sw.currentState;
            sw.pendingFlip = false;
            g_switchFlips++;
            
            // Reset counters
            if (sw.isGlobal) {
                sw.globalCounter = 0;
            } else {
                for (int dir = 0; dir < 4; ++dir) {
                    sw.counters[dir] = 0;
                }
            }
            
            const char* stateName = (sw.currentState == 0) ? sw.state0Name : sw.state1Name;
            std::cout << "Switch " << sw.letter << " flipped to state " << sw.currentState 
                     << " (" << stateName << ")\n";
        }
    }
}

// ----------------------------------------------------------------------------
// UPDATE SIGNAL LIGHTS
// ----------------------------------------------------------------------------
void updateSignalLights() {
    // Placeholder for signal light computation
    // GREEN = path clear, YELLOW = train within 2 tiles, RED = blocked
}

// ----------------------------------------------------------------------------
// TOGGLE SWITCH STATE (Manual)
// ----------------------------------------------------------------------------
void toggleSwitchState(int switchIndex) {
    if (switchIndex < 0 || switchIndex >= 26) return;
    
    SwitchData& sw = g_switches[switchIndex];
    if (sw.letter >= 'A' && sw.letter <= 'Z') {
        sw.currentState = 1 - sw.currentState;
        const char* stateName = (sw.currentState == 0) ? sw.state0Name : sw.state1Name;
        std::cout << "Switch " << sw.letter << " manually toggled to " << stateName << "\n";
    }
}
