#ifndef GUARD_CLICK_TO_MOVE_H
#define GUARD_CLICK_TO_MOVE_H

// Walking with the mouse, when the player chose to play with the mouse only.

// Call this each frame on the map, before the game reads the buttons. Adds the
// buttons that take the player to where the mouse clicked.
void ClickToMove(u16 *newKeys, u16 *heldKeys);
// Whether the player double-clicked to run there.
bool32 ClickToMoveIsRunning(void);
// Call this when the player walks into a neighboring map, with how far the
// coordinates move.
void ClickToMoveChangeMap(s32 x, s32 y);

#endif // GUARD_CLICK_TO_MOVE_H
