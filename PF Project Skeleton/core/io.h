#ifndef IO_H
#define IO_H

// ============================================================================
// IO.H - Level I/O and logging
// ============================================================================
// This module handles:
// - Loading level files (.lvl format)
// - Initializing and managing log files (CSV format)
// - Appending simulation state to logs during runtime
// - Writing final metrics and statistics
//
// All functions are no-parameter and use global simulation state from
// simulation_state.h for reading and writing data.
// ============================================================================

// ----------------------------------------------------------------------------
// LEVEL LOADING
// ============================================================================
// Load a .lvl file into the global grid and spawn/destination points.
// File path is determined by LEVEL_FILE environment variable or defaults to
// data/levels/complex_network.lvl.
// Returns true on success, false if file not found or invalid.
// 
// Expected format:
// - Each line is a row of the grid (characters: '.', '#', 'A'-'Z', 'S', 'D')
// - '.' = empty, '#' = wall, 'A'-'Z' = switches, 'S' = spawn, 'D' = destination
// 
bool loadLevelFile();

// ----------------------------------------------------------------------------
// LOGGING INITIALIZATION
// ============================================================================
// Create or clear the out/ directory and initialize CSV log files with headers.
// Called once at the start of simulation.
// 
// Files created:
// - out/trace.csv     : Train positions and states per tick
// - out/switches.csv  : Switch modes and states per tick
// - out/signals.csv   : Signal colors per tick
// - out/metrics.txt   : Final simulation summary
// 
void initializeLogFiles();

// ----------------------------------------------------------------------------
// RUNTIME LOGGING
// ============================================================================
// Append the current state of all trains to out/trace.csv.
// Called once per simulation tick.
// Format: tick,train_id,x,y,direction,state
// 
void logTrainTrace();

// Append the current state of all switches to out/switches.csv.
// Called once per simulation tick.
// Format: tick,switch_id,mode,state
// 
void logSwitchState();

// Append the current signal colors of all switches to out/signals.csv.
// Called once per simulation tick.
// Format: tick,switch_id,signal_color
// 
void logSignalState();

// Write final simulation metrics and statistics to out/metrics.txt.
// Called once at the end of the simulation.
// Includes: trains delivered/crashed, switch flips, grid dimensions, weather, etc.
// 
void writeMetrics();

#endif
