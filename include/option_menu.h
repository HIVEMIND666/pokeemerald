#ifndef GUARD_OPTION_MENU_H
#define GUARD_OPTION_MENU_H

void CB2_InitOptionMenu(void);

enum
{
    WIN_OPTION_HEADER,
    WIN_OPTIONS
};

// For the pages that controls_menu.c draws in the same windows. The first row is 0, and
// -1 highlights the box at the top.
void OptionMenu_Print(u8 windowId, u8 fontId, const u8 *text, s32 x, s32 y, bool32 selected);
void OptionMenu_HighlightRow(s32 row);

#endif // GUARD_OPTION_MENU_H
