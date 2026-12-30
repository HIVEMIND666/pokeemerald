#ifndef GUARD_CONTROLS_MENU_H
#define GUARD_CONTROLS_MENU_H

// Shows the pages for changing the keys in the option menu's windows. Takes over the
// option menu's task until it calls "close".
void OpenControlsMenu(u8 taskId, void (*close)(u8 taskId));

#endif // GUARD_CONTROLS_MENU_H
