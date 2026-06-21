#include "grid.h"
#include "simulation_state.h"

// ============================================================================
// GRID.CPP - Grid utilities
// ============================================================================

// ----------------------------------------------------------------------------
// Check if a position is inside the grid.
// ----------------------------------------------------------------------------
bool isInBounds(int x, int y) {
    return x >= 0 && x < g_gridWidth && y >= 0 && y < g_gridHeight;
}

// ----------------------------------------------------------------------------
// Check if a tile is a track tile.
// ----------------------------------------------------------------------------
bool isTrackTile(char t) {
    return t == '-' || t == '|' || t == '+' || t == '/' || t == '\\' || 
           t == '=' || t == 'S' || t == 'D' || (t >= 'A' && t <= 'Z');
}

// ----------------------------------------------------------------------------
// Check if a tile is a switch.
// ----------------------------------------------------------------------------
bool isSwitchTile(char t) {
    return t >= 'A' && t <= 'Z';
}

// ----------------------------------------------------------------------------
// Get switch index from character.
// ----------------------------------------------------------------------------
int getSwitchIndex(char t) {
    if (t >= 'A' && t <= 'Z')
        return t - 'A';
    return -1;
}

// ----------------------------------------------------------------------------
// Check if a position is a spawn point.
// ----------------------------------------------------------------------------
bool isSpawnPoint(int x, int y) {
    for (int i = 0; i < g_spawnCount; ++i) {
        if (g_spawnX[i] == x && g_spawnY[i] == y)
            return true;
    }
    return false;
}

// ----------------------------------------------------------------------------
// Check if a position is a destination.
// ----------------------------------------------------------------------------
bool isDestinationPoint(int x, int y) {
    for (int i = 0; i < g_destCount; ++i) {
        if (g_destX[i] == x && g_destY[i] == y)
            return true;
    }
    return false;
}

// ----------------------------------------------------------------------------
// Toggle a safety tile.
// ----------------------------------------------------------------------------
bool toggleSafetyTile(int x, int y) {
    if (!isInBounds(x, y))
        return false;
    
    if (g_grid[y][x] == '=') {
        // Remove safety tile - restore to track
        g_grid[y][x] = '-';  // Default to horizontal track
        return true;
    } else if (g_grid[y][x] == '-' || g_grid[y][x] == '|') {
        // Place safety tile
        g_grid[y][x] = '=';
        return true;
    }
    
    return false;
}
