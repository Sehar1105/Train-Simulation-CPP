#include "app.h"
#include "../core/simulation_state.h"
#include "../core/simulation.h"
#include "../core/grid.h"
#include "../core/switches.h"
#include "../core/io.h"
#include <SFML/Graphics.hpp>
#include <iostream>
#include <cmath>
#include <cstdio>

// ============================================================================
// APP.CPP - Implementation of SFML application (NO CLASSES)
// ============================================================================

// ----------------------------------------------------------------------------
// GLOBAL VARIABLES FOR APP STATE
// ----------------------------------------------------------------------------
static sf::RenderWindow* g_window = nullptr;
static sf::Font g_font;
static bool g_fontLoaded = false;

// View for camera (panning/zoom)
static sf::View g_camera;

// Simulation state
static bool g_isPaused = false;
static bool g_isStepMode = false;

// Mouse state
static bool g_isDragging = false;
static int g_lastMouseX = 0;
static int g_lastMouseY = 0;

// Grid rendering parameters
static float g_cellSize = 40.0f;
static float g_gridOffsetX = 50.0f;
static float g_gridOffsetY = 50.0f;

// ----------------------------------------------------------------------------
// INITIALIZATION
// ----------------------------------------------------------------------------
// This function will initialize the SFML application window and resources.
// It creates a render window with a specified size and title, sets the
// framerate limit, attempts to load a font file for text rendering, and
// initializes the camera view. Returns true on success, false on failure.
// This should be called once at the start of the application before entering
// the main loop.
// ----------------------------------------------------------------------------
bool initializeApp() {
	// Create the render window
	try {
		g_window = new sf::RenderWindow(sf::VideoMode(1024, 768), "Switchback Rails");
	} catch (...) {
		std::fprintf(stderr, "Failed to create SFML window\n");
		return false;
	}

	g_window->setFramerateLimit(60);

	// Attempt to load a font from Sprites/ directory; not fatal if missing
	g_fontLoaded = g_font.loadFromFile("Sprites/arial.TTF");
	if (!g_fontLoaded) {
		std::fprintf(stderr, "Warning: could not load font Sprites/arial.TTF\n");
	}

	// Initialize camera to the default view
	g_camera = g_window->getDefaultView();

	return true;
}

// ----------------------------------------------------------------------------
// MAIN RUN LOOP
// ----------------------------------------------------------------------------
// This function will run the main application loop. It handles event processing,
// simulation updates, and rendering. The loop continues while the window is open.
// It processes SFML events (window close, keyboard input, mouse input), updates
// the simulation at a fixed interval (2 ticks per second) when not paused,
// checks if the simulation is complete, and renders the current frame. Keyboard
// controls: SPACE to pause/resume, PERIOD to step one tick, ESC to exit. The
// loop exits when the window is closed or ESC is pressed.
// ----------------------------------------------------------------------------
void runApp() {
	if (!g_window) return;

	const float tickInterval = 0.5f; // 2 ticks per second
	sf::Clock clock;
	float accumulator = 0.0f;

	while (g_window->isOpen()) {
		sf::Event event;
		while (g_window->pollEvent(event)) {
			if (event.type == sf::Event::Closed) {
				g_window->close();
			} else if (event.type == sf::Event::KeyPressed) {
				if (event.key.code == sf::Keyboard::Escape) {
					g_window->close();
				} else if (event.key.code == sf::Keyboard::Space) {
					g_isPaused = !g_isPaused;
				} else if (event.key.code == sf::Keyboard::Period) {
					g_isStepMode = true;
					g_isPaused = true;
				}
			} else if (event.type == sf::Event::MouseButtonPressed) {
				if (event.mouseButton.button == sf::Mouse::Left) {
					g_isDragging = true;
					g_lastMouseX = event.mouseButton.x;
					g_lastMouseY = event.mouseButton.y;
				}
			} else if (event.type == sf::Event::MouseButtonReleased) {
				if (event.mouseButton.button == sf::Mouse::Left) g_isDragging = false;
			} else if (event.type == sf::Event::MouseMoved) {
				if (g_isDragging) {
					int dx = event.mouseMove.x - g_lastMouseX;
					int dy = event.mouseMove.y - g_lastMouseY;
					g_lastMouseX = event.mouseMove.x;
					g_lastMouseY = event.mouseMove.y;
					// Move view by pixel delta
					g_camera.move(-dx, -dy);
					g_window->setView(g_camera);
				}
			} else if (event.type == sf::Event::MouseWheelScrolled) {
				if (event.mouseWheelScroll.delta > 0) g_camera.zoom(0.9f);
				else g_camera.zoom(1.1f);
				g_window->setView(g_camera);
			}
		}

		float dt = clock.restart().asSeconds();
		accumulator += dt;

		if ((!g_isPaused && accumulator >= tickInterval) || (g_isPaused && g_isStepMode)) {
			// Run one simulation tick
			simulateOneTick();
			accumulator = 0.0f;
			g_isStepMode = false;
		}

		// Render
		g_window->clear(sf::Color(40, 40, 40));

		// Draw grid
		for (int y = 0; y < g_gridHeight; ++y) {
			for (int x = 0; x < g_gridWidth; ++x) {
				float px = g_gridOffsetX + x * g_cellSize;
				float py = g_gridOffsetY + y * g_cellSize;
				
				char tile = g_grid[y][x];
                
                // Draw track tiles with simple shapes
                sf::RectangleShape cell(sf::Vector2f(g_cellSize - 2, g_cellSize - 2));
                cell.setPosition(px, py);
                
                // Color and draw tiles based on type
                if (tile == '-') {
                    // Horizontal track - draw horizontal line
                    cell.setFillColor(sf::Color(60, 60, 60));
                    g_window->draw(cell);
                    sf::RectangleShape track(sf::Vector2f(g_cellSize - 4, 6));
                    track.setPosition(px + 2, py + g_cellSize/2 - 3);
                    track.setFillColor(sf::Color(140, 140, 140));
                    g_window->draw(track);
                } else if (tile == '|') {
                    // Vertical track - draw vertical line
                    cell.setFillColor(sf::Color(60, 60, 60));
                    g_window->draw(cell);
                    sf::RectangleShape track(sf::Vector2f(6, g_cellSize - 4));
                    track.setPosition(px + g_cellSize/2 - 3, py + 2);
                    track.setFillColor(sf::Color(140, 140, 140));
                    g_window->draw(track);
                } else if (tile == '/' || tile == '\\') {
                    // Curve - draw diagonal
                    cell.setFillColor(sf::Color(60, 60, 60));
                    g_window->draw(cell);
                    sf::RectangleShape track(sf::Vector2f(g_cellSize * 1.2f, 6));
                    track.setPosition(px + g_cellSize/2, py + g_cellSize/2);
                    track.setOrigin(track.getSize().x / 2, track.getSize().y / 2);
                    track.setRotation(tile == '/' ? -45 : 45);
                    track.setFillColor(sf::Color(140, 140, 140));
                    g_window->draw(track);
                } else if (tile == '+') {
                    // Crossing - draw both horizontal and vertical
                    cell.setFillColor(sf::Color(60, 60, 60));
                    g_window->draw(cell);
                    sf::RectangleShape hTrack(sf::Vector2f(g_cellSize - 4, 6));
                    hTrack.setPosition(px + 2, py + g_cellSize/2 - 3);
                    hTrack.setFillColor(sf::Color(150, 150, 100));
                    g_window->draw(hTrack);
                    sf::RectangleShape vTrack(sf::Vector2f(6, g_cellSize - 4));
                    vTrack.setPosition(px + g_cellSize/2 - 3, py + 2);
                    vTrack.setFillColor(sf::Color(150, 150, 100));
                    g_window->draw(vTrack);
                } else if (tile == 'S') {
                    // Spawn point - green square with 'S'
                    cell.setFillColor(sf::Color(50, 150, 50));
                    g_window->draw(cell);
                } else if (tile == 'D') {
                    // Destination - blue square with 'D'
                    cell.setFillColor(sf::Color(50, 50, 200));
                    g_window->draw(cell);
                } else if (tile == '=') {
                    // Safety buffer - yellow track
                    cell.setFillColor(sf::Color(60, 60, 60));
                    g_window->draw(cell);
                    sf::RectangleShape track(sf::Vector2f(g_cellSize - 4, 6));
                    track.setPosition(px + 2, py + g_cellSize/2 - 3);
                    track.setFillColor(sf::Color(200, 200, 50));
                    g_window->draw(track);
                } else if (tile >= 'A' && tile <= 'Z') {
                    // Switch - purple square
                    cell.setFillColor(sf::Color(150, 100, 150));
                    g_window->draw(cell);
                } else {
                    // Empty space
                    cell.setFillColor(sf::Color(30, 30, 30));
                    g_window->draw(cell);
                }
			}
		}

		// Draw trains as colored circles
		for (int i = 0; i < g_trainCount; ++i) {
			const Train& t = g_trains[i];
			if (t.spawned && t.state != TRAIN_CRASHED && t.state != TRAIN_ARRIVED) {
				float px = g_gridOffsetX + t.x * g_cellSize;
				float py = g_gridOffsetY + t.y * g_cellSize;
				
				sf::CircleShape train(g_cellSize / 3.5f);
				train.setPosition(px + g_cellSize/2 - train.getRadius(), py + g_cellSize/2 - train.getRadius());
				
				// Color based on train color index
				sf::Color colors[] = {
					sf::Color::Red, sf::Color::Green, sf::Color::Blue,
					sf::Color::Yellow, sf::Color::Magenta, sf::Color::Cyan,
					sf::Color(255, 128, 0), // Orange
					sf::Color(255, 192, 203) // Pink
				};
				train.setFillColor(colors[t.colorIndex % 8]);
				train.setOutlineThickness(2);
				train.setOutlineColor(sf::Color::White);
				
				g_window->draw(train);
			}
		}

		// Draw UI
		if (g_fontLoaded) {
			sf::Text status;
			status.setFont(g_font);
			status.setCharacterSize(18);
			status.setFillColor(sf::Color::White);
			status.setPosition(8.f, 8.f);
			if (g_isPaused) status.setString("PAUSED - Space to resume | . to step | Esc to exit");
			else status.setString("Running - Space to pause | . to step | Esc to exit");
			g_window->draw(status);
			
			// Stats
			char stats[256];
			std::sprintf(stats, "Tick: %d | Trains: %d | Delivered: %d | Crashed: %d",
			            g_currentTick, g_trainCount, g_trainsDelivered, g_trainsCrashed);
			sf::Text statsText;
			statsText.setFont(g_font);
			statsText.setCharacterSize(16);
			statsText.setFillColor(sf::Color::White);
			statsText.setPosition(8.f, 32.f);
			statsText.setString(stats);
			g_window->draw(statsText);
		}

		g_window->display();

		if (isSimulationComplete()) {
			std::cout << "\n=== Simulation Complete ===\n";
			writeMetrics();
			g_isPaused = true;
		}
	}
}
// ----------------------------------------------------------------------------
// CLEANUP
// ----------------------------------------------------------------------------
// This function will clean up all resources and close the application window.
// It deletes the render window object and sets the pointer to nullptr. This
// should be called once at the end of the application before exiting to ensure
// proper resource cleanup.
// ----------------------------------------------------------------------------
void cleanupApp() {
	if (g_window) {
		g_window->close();
		delete g_window;
		g_window = nullptr;
	}
}
