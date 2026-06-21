#ifndef GRID_H
#define GRID_H

// ============================================================================
// GRID.H - Grid manipulation functions
// ============================================================================

// Check if a position is within grid bounds
bool isInBounds(int x, int y);

// Check if a tile is a track (can trains move on it?)
bool isTrackTile(char t);

// Check if a tile is a switch (A-Z)
bool isSwitchTile(char t);

// Get the switch index (0-25) from a switch character (A-Z)
int getSwitchIndex(char t);

// Check if a position is a spawn point
bool isSpawnPoint(int x, int y);

// Check if a position is a destination point
bool isDestinationPoint(int x, int y);

// Place or remove a safety tile at a position (for mouse editing)
bool toggleSafetyTile(int x, int y);

#endif
