#ifndef GUARD_KEY_HINTS_H
#define GUARD_KEY_HINTS_H

// Pictures of the keys that the player chose, for the hints on the screen.

#define KEY_CAP_HEIGHT 12

s32 GetTinyTextWidth(const char *text);

// Draws a picture of the key for an action into a window. Returns its width.
s32 GetKeyCapWidth(u32 action);
s32 DrawKeyCap(u32 windowId, u32 action, s32 x, s32 y);

// Draws the name of the key into tiles, between two columns. Leaves out what doesn't fit.
void DrawKeyNameOnTiles(u8 *tiles, u32 widthInTiles, u32 action, s32 left, s32 right, s32 y, u32 color);
void FillTilesRect(u8 *tiles, u32 widthInTiles, s32 x, s32 y, s32 width, s32 height, u32 color);

#endif // GUARD_KEY_HINTS_H
