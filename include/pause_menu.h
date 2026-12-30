#ifndef GUARD_PAUSE_MENU_H
#define GUARD_PAUSE_MENU_H

// Runs between frames. Opens the pause menu when the player asks for it, and
// returns once it has closed.
void PauseMenu_Update(void);
bool32 PauseMenu_IsOpen(void);

// Buttons that were held when the game resumed, and don't count until released.
u16 PauseMenu_FilterKeys(u16 keys);

// For screens where the Start Button does something else. Call this instead of
// JOY_NEW(START_BUTTON), so that it doesn't also open the pause menu.
bool32 IsStartButtonPressed(void);

// Whether the player asked for the start menu in the middle of a step.
bool32 PauseMenu_IsStartMenuRequested(void);

void CB2_InitPauseMenu(void);

#endif // GUARD_PAUSE_MENU_H
