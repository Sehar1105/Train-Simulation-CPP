#ifndef SWITCHES_H
#define SWITCHES_H

// ============================================================================
// SWITCHES.H - Switch logic
// ============================================================================

// Update counters when trains enter switches
void updateSwitchCounters();

// Queue flips when counters reach K
void queueSwitchFlips();

// Apply queued flips after movement
void applyDeferredFlips();

// Update switch signal colors
void updateSignalLights();

// Manually toggle a switch state
void toggleSwitchState(int switchIndex);

// Get output direction from switch based on entry direction and state
int getSwitchOutputDirection(int switchIndex, int entryDir);

#endif
