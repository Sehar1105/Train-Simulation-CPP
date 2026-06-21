#include "trains.h"
#include "simulation_state.h"
#include "grid.h"
#include "switches.h"
#include <cstdlib>
#include <cmath>
#include <iostream>

// ============================================================================
// TRAINS.CPP - Train logic
// ============================================================================

struct PlannedMove {
    int trainIndex;
    int nextX, nextY;
    int nextDir;
};

static PlannedMove g_plannedMoves[MAX_TRAINS];
static int g_plannedCount = 0;

// ----------------------------------------------------------------------------
// HELPER: Calculate Manhattan distance
// ----------------------------------------------------------------------------
static int manhattanDistance(int x1, int y1, int x2, int y2) {
    return std::abs(x2 - x1) + std::abs(y2 - y1);
}

// ----------------------------------------------------------------------------
// HELPER: Find closest destination for a train
// ----------------------------------------------------------------------------
static void findClosestDestination(int x, int y, int& destX, int& destY) {
    int minDist = 99999;
    destX = -1;
    destY = -1;
    
    for (int i = 0; i < g_destCount; ++i) {
        int dist = manhattanDistance(x, y, g_destX[i], g_destY[i]);
        if (dist < minDist) {
            minDist = dist;
            destX = g_destX[i];
            destY = g_destY[i];
        }
    }
}

// ----------------------------------------------------------------------------
// SPAWN TRAINS FOR CURRENT TICK
// ----------------------------------------------------------------------------
void spawnTrainsForTick() {
    for (int i = 0; i < g_scheduleCount; ++i) {
        TrainSchedule& schedule = g_trainSchedule[i];
        
        if (schedule.tick == g_currentTick && g_trainCount < MAX_TRAINS) {
            // Check if spawn point is free
            bool occupied = false;
            for (int j = 0; j < g_trainCount; ++j) {
                if (g_trains[j].spawned && g_trains[j].x == schedule.x && g_trains[j].y == schedule.y) {
                    occupied = true;
                    break;
                }
            }
            
            if (!occupied) {
                // Check if the tile is valid
                if (!isInBounds(schedule.x, schedule.y)) {
                    schedule.tick++;
                    continue;
                }
                
                Train& t = g_trains[g_trainCount];
                t.id = g_trainCount;
                t.x = schedule.x;
                t.y = schedule.y;
                t.direction = schedule.direction;
                t.colorIndex = schedule.colorIndex;
                t.state = TRAIN_MOVING;
                t.spawned = true;
                t.spawnTick = g_currentTick;
                t.waitTicks = 0;
                
                // Find closest destination
                findClosestDestination(t.x, t.y, t.destinationX, t.destinationY);
                
                g_trainCount++;
                
                std::cout << "Train " << t.id << " spawned at (" << t.x << "," << t.y << ")\n";
            } else {
                // Retry next tick
                schedule.tick++;
            }
        }
    }
}

// ----------------------------------------------------------------------------
// GET NEXT DIRECTION based on current tile and direction
// ----------------------------------------------------------------------------
int getNextDirection(int x, int y, int currentDir, char tile) {
    // For curves
    if (tile == '/') {
        if (currentDir == DIR_NORTH) return DIR_EAST;
        if (currentDir == DIR_EAST) return DIR_NORTH;
        if (currentDir == DIR_SOUTH) return DIR_WEST;
        if (currentDir == DIR_WEST) return DIR_SOUTH;
    }
    if (tile == '\\') {
        if (currentDir == DIR_NORTH) return DIR_WEST;
        if (currentDir == DIR_WEST) return DIR_NORTH;
        if (currentDir == DIR_SOUTH) return DIR_EAST;
        if (currentDir == DIR_EAST) return DIR_SOUTH;
    }
    
    // For switches - will be handled by switch logic
    
    // Default: maintain direction
    return currentDir;
}

// ----------------------------------------------------------------------------
// SMART ROUTING AT CROSSING
// ----------------------------------------------------------------------------
int getSmartDirectionAtCrossing(int x, int y, int destX, int destY, int currentDir) {
    // Choose direction that minimizes distance to destination
    int dx = destX - x;
    int dy = destY - y;
    
    // Prefer horizontal or vertical movement toward destination
    if (std::abs(dx) > std::abs(dy)) {
        if (dx > 0) return DIR_EAST;
        if (dx < 0) return DIR_WEST;
    } else {
        if (dy > 0) return DIR_SOUTH;
        if (dy < 0) return DIR_NORTH;
    }
    
    // Default: maintain current direction
    return currentDir;
}

// ----------------------------------------------------------------------------
// DETERMINE NEXT POSITION for a single train
// ----------------------------------------------------------------------------
bool determineNextPosition(Train& t, int& nextX, int& nextY, int& nextDir) {
    if (!t.spawned || t.state != TRAIN_MOVING) {
        return false;
    }
    
    // Handle wait ticks (from safety buffer)
    if (t.waitTicks > 0) {
        nextX = t.x;
        nextY = t.y;
        nextDir = t.direction;
        return true;
    }
    
    // Calculate next position based on direction
    nextX = t.x;
    nextY = t.y;
    nextDir = t.direction;
    
    if (t.direction == DIR_NORTH) nextY--;
    else if (t.direction == DIR_EAST) nextX++;
    else if (t.direction == DIR_SOUTH) nextY++;
    else if (t.direction == DIR_WEST) nextX--;
    
    // Check bounds
    if (!isInBounds(nextX, nextY)) {
        return false;
    }
    
    char nextTile = g_grid[nextY][nextX];
    
    // Check if next tile is valid track
    if (!isTrackTile(nextTile)) {
        return false;
    }
    
    // Update direction based on next tile
    if (nextTile == '+') {
        // Crossing: use smart routing
        nextDir = getSmartDirectionAtCrossing(nextX, nextY, t.destinationX, t.destinationY, t.direction);
    } else if (isSwitchTile(nextTile)) {
        // Switch: let switch determine direction
        int switchIdx = getSwitchIndex(nextTile);
        nextDir = getSwitchOutputDirection(switchIdx, t.direction);
    } else {
        // Regular track: update direction
        nextDir = getNextDirection(nextX, nextY, t.direction, nextTile);
    }
    
    return true;
}

// ----------------------------------------------------------------------------
// DETERMINE ALL ROUTES (PHASE 2)
// ----------------------------------------------------------------------------
void determineAllRoutes() {
    g_plannedCount = 0;
    for (int i = 0; i < g_trainCount; ++i) {
        Train& t = g_trains[i];
        
        if (!t.spawned || t.state != TRAIN_MOVING) continue;
        
        int nextX, nextY, nextDir;
        if (determineNextPosition(t, nextX, nextY, nextDir)) {
            g_plannedMoves[g_plannedCount].trainIndex = i;
            g_plannedMoves[g_plannedCount].nextX = nextX;
            g_plannedMoves[g_plannedCount].nextY = nextY;
            g_plannedMoves[g_plannedCount].nextDir = nextDir;
            g_plannedCount++;
        }
    }
}

// ----------------------------------------------------------------------------
// DETECT COLLISIONS WITH DISTANCE-BASED PRIORITY
// ----------------------------------------------------------------------------
void detectCollisions() {
    // Mark trains that should wait
    bool shouldWait[MAX_TRAINS] = {false};
    
    // Check for same-tile collisions
    for (int i = 0; i < g_plannedCount; ++i) {
        for (int j = i + 1; j < g_plannedCount; ++j) {
            PlannedMove& moveI = g_plannedMoves[i];
            PlannedMove& moveJ = g_plannedMoves[j];
            
            // Same destination collision
            if (moveI.nextX == moveJ.nextX && moveI.nextY == moveJ.nextY) {
                Train& trainI = g_trains[moveI.trainIndex];
                Train& trainJ = g_trains[moveJ.trainIndex];
                
                int distI = manhattanDistance(trainI.x, trainI.y, trainI.destinationX, trainI.destinationY);
                int distJ = manhattanDistance(trainJ.x, trainJ.y, trainJ.destinationX, trainJ.destinationY);
                
                if (distI > distJ) {
                    shouldWait[moveJ.trainIndex] = true;
                } else if (distJ > distI) {
                    shouldWait[moveI.trainIndex] = true;
                } else {
                    // Equal distance: both crash
                    trainI.state = TRAIN_CRASHED;
                    trainJ.state = TRAIN_CRASHED;
                    g_trainsCrashed += 2;
                    shouldWait[moveI.trainIndex] = true;
                    shouldWait[moveJ.trainIndex] = true;
                }
            }
            
            // Head-on swap collision
            if (moveI.nextX == g_trains[moveJ.trainIndex].x && 
                moveI.nextY == g_trains[moveJ.trainIndex].y &&
                moveJ.nextX == g_trains[moveI.trainIndex].x &&
                moveJ.nextY == g_trains[moveI.trainIndex].y) {
                
                Train& trainI = g_trains[moveI.trainIndex];
                Train& trainJ = g_trains[moveJ.trainIndex];
                
                int distI = manhattanDistance(trainI.x, trainI.y, trainI.destinationX, trainI.destinationY);
                int distJ = manhattanDistance(trainJ.x, trainJ.y, trainJ.destinationX, trainJ.destinationY);
                
                if (distI > distJ) {
                    shouldWait[moveJ.trainIndex] = true;
                } else if (distJ > distI) {
                    shouldWait[moveI.trainIndex] = true;
                } else {
                    trainI.state = TRAIN_CRASHED;
                    trainJ.state = TRAIN_CRASHED;
                    g_trainsCrashed += 2;
                    shouldWait[moveI.trainIndex] = true;
                    shouldWait[moveJ.trainIndex] = true;
                }
            }
        }
    }
    
    // Apply wait status - only set to 1, don't keep incrementing
    for (int i = 0; i < g_plannedCount; ++i) {
        if (shouldWait[g_plannedMoves[i].trainIndex]) {
            // Set wait ticks to 1 instead of incrementing to prevent infinite accumulation
            if (g_trains[g_plannedMoves[i].trainIndex].waitTicks == 0) {
                g_trains[g_plannedMoves[i].trainIndex].waitTicks = 1;
                g_totalWaitTicks++;
            }
        }
    }
}

// ----------------------------------------------------------------------------
// MOVE ALL TRAINS (PHASE 5)
// ----------------------------------------------------------------------------
void moveAllTrains() {
    for (int i = 0; i < g_plannedCount; ++i) {
        PlannedMove& move = g_plannedMoves[i];
        Train& t = g_trains[move.trainIndex];
        
        if (t.state != TRAIN_MOVING) continue;
        
        // Handle wait ticks
        if (t.waitTicks > 0) {
            t.waitTicks--;
            continue;
        }
        
        // Check bounds before moving
        if (!isInBounds(move.nextX, move.nextY)) {
            t.state = TRAIN_CRASHED;
            g_trainsCrashed++;
            std::cout << "Train " << t.id << " crashed (out of bounds)\n";
            continue;
        }
        
        // Move train
        t.x = move.nextX;
        t.y = move.nextY;
        t.direction = move.nextDir;
        
        // Check for safety buffer
        char tile = g_grid[t.y][t.x];
        if (tile == '=') {
            t.waitTicks = 1;  // Wait 1 tick
        }
    }
}

// ----------------------------------------------------------------------------
// CHECK ARRIVALS
// ----------------------------------------------------------------------------
void checkArrivals() {
    for (int i = 0; i < g_trainCount; ++i) {
        Train& t = g_trains[i];
        
        if (t.spawned && t.state == TRAIN_MOVING) {
            if (isDestinationPoint(t.x, t.y)) {
                t.state = TRAIN_ARRIVED;
                g_trainsDelivered++;
                std::cout << "Train " << t.id << " arrived at destination (" << t.x << "," << t.y << ")\n";
            }
        }
    }
}

// ----------------------------------------------------------------------------
// APPLY EMERGENCY HALT
// ----------------------------------------------------------------------------
void applyEmergencyHalt() {
    if (!g_emergencyHaltActive) return;
    
    for (int i = 0; i < g_trainCount; ++i) {
        Train& t = g_trains[i];
        if (!t.spawned) continue;
        
        int dist = manhattanDistance(t.x, t.y, g_emergencyHaltX, g_emergencyHaltY);
        if (dist <= g_emergencyHaltRadius) {
            t.waitTicks = 3;
        }
    }
}

// ----------------------------------------------------------------------------
// UPDATE EMERGENCY HALT
// ----------------------------------------------------------------------------
void updateEmergencyHalt() {
    if (g_emergencyHaltActive) {
        g_emergencyHaltTimer--;
        if (g_emergencyHaltTimer <= 0) {
            g_emergencyHaltActive = false;
        }
    }
}
