#include "app.h"
#include "../core/simulation_state.h"
#include "../core/simulation.h"
#include "../core/io.h"
#include <iostream>
#include <cstdlib>

// ============================================================================
// MAIN.CPP - Entry point of the application (NO CLASSES)
// ============================================================================

// ----------------------------------------------------------------------------
// MAIN ENTRY POINT
// ----------------------------------------------------------------------------
// This function is the main entry point of the application. It handles command
// line arguments to specify the level file to load, loads the level file using
// loadLevelFile, initializes the simulation system, initializes the SFML
// application window, prints control instructions to the console, runs the
// main application loop, cleans up resources, and prints final simulation
// statistics. Returns 0 on success, 1 on error (e.g., failed to load level
// file or initialize application).
// ----------------------------------------------------------------------------
int main(int argc, char** argv) {
	// Check for headless mode
	bool headless = false;
	const char* levelFile = nullptr;
	
	for (int i = 1; i < argc; ++i) {
		if (std::string(argv[i]) == "--headless") {
			headless = true;
		} else {
			levelFile = argv[i];
		}
	}
	
	// If a level path is provided, expose it to modules that read LEVEL_FILE
	if (levelFile) {
		setenv("LEVEL_FILE", levelFile, 1);
	}

	// Initialize global simulation state
	initializeSimulationState();

	// Load level file
	if (!loadLevelFile()) {
		std::cerr << "Failed to load level file. Exiting.\n";
		return 1;
	}

	// Prepare logs
	initializeLogFiles();

	if (headless) {
		// Run headless simulation
		initializeSimulation();
		std::cout << "Running in headless mode (max 100 ticks)...\n";
		
		for (int i = 0; i < 100 && !isSimulationComplete(); ++i) {
			simulateOneTick();
		}
		
		writeMetrics();
		std::cout << "Simulation complete.\n";
	} else {
		// Initialize SFML app
		if (!initializeApp()) {
			std::cerr << "Failed to initialize application.\n";
			return 1;
		}

		// Initialize simulation (may be a no-op if unimplemented)
		initializeSimulation();

		std::cout << "Controls: Space (pause/resume), . (step), Esc (exit)\n";

		// Run the application loop
		runApp();

		// Cleanup and write final metrics
		cleanupApp();
		writeMetrics();
	}

	std::cout << "Exiting.\n";
	return 0;
}
