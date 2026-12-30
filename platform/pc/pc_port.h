#ifndef GUARD_PC_PORT_H
#define GUARD_PC_PORT_H

// Interface between the decompiled game and the PC platform layer.
// Included by every game source file through global.h.

// Runs one 59.73 Hz video frame: draws the 160 visible scanlines, fires the
// HBlank/VCount/VBlank handlers at the same points the GBA would, outputs
// audio, polls input and waits until it is time for the next frame.
void PcRunFrame(void);

// Called when the game finds that work done by the VBlank interrupt is still
// pending. Some code, such as map loading, checks in a loop without waiting
// for VBlank itself. After many checks in one frame, this runs a frame so
// that such loops can finish.
void PcPollVBlank(void);

// How much more of the map than the GBA the game shows, in pixels past each edge
// of the original screen area.
extern int gPcViewExtraX;
extern int gPcViewExtraY;

// Records which part of the map to draw in the next frame. Called at VBlank.
void PcUpdateFieldView(void);

// The window sizes offered in the option menu. PcListResolutions makes the list,
// returns the index of the current size and sets the length.
int PcListResolutions(int *count);
void PcGetResolution(int index, int *width, int *height);
void PcSetResolution(int index);

// Settings that belong to the PC port and are kept in pokeemerald.ini.
enum
{
    PC_SETTING_CONTROLS,
    PC_SETTING_ALWAYS_RUN,
    PC_SETTING_MUSIC_VOLUME,
    PC_SETTING_SOUND_VOLUME,
    PC_SETTING_FAST_FORWARD, // 2, 4 or 8 times the normal speed
    PC_SETTING_COUNT
};

enum
{
    PC_CONTROLS_KEYBOARD,
    PC_CONTROLS_KEYS_AND_MOUSE,
    PC_CONTROLS_MOUSE, // the player walks to where the mouse clicks
    PC_CONTROLS_COUNT
};

#define PC_MAX_VOLUME 10

void PcLoadSettings(void);
int PcGetSetting(int setting);
void PcSetSetting(int setting, int value);
// These two also have their own keys, F7 and F8.
int PcGetWideView(void);
void PcSetWideView(int on);
int PcGetSmallInterface(void);
void PcSetSmallInterface(int on);

// The autosave, a second save file. PcStartAutosave makes it a copy of the save
// memory and directs reads and writes to it, as does PcUseAutosave(TRUE), until
// PcFinishAutosave, which puts it in its file, or PcUseAutosave(FALSE).
// PcFinishAutosave can keep the file that was there under another name, and returns
// FALSE if writing failed.
void PcStartAutosave(void);
int PcFinishAutosave(int keepOld);
void PcUseAutosave(int use);
// Whether some sectors are the same in the autosave and the save memory.
int PcAutosaveHasSameSectors(int first, int count);
void PcDeleteAutosave(void);
// The player's choice to have autosaves or not, kept in pokeemerald.ini.
int PcGetAutosave(void);
void PcSetAutosave(int on);

// Shows a small picture in the top right corner, over everything else, until it is
// called again with NULL. Shows only the lowest rows, so that it can slide in.
#define PC_NOTICE_TRANSPARENT 0x8000
void PcSetNotice(const unsigned short *pixels, int width, int height, int rows);

// Whether the key for running is held. It isn't one of the GBA's buttons.
int PcRunHeld(void);

// Call these each frame that a screen takes typed text. While it does, the keys that
// type are not the GBA's buttons. PcGetTypedChar returns the next character: ASCII,
// '\b' for Backspace or '\r' for Enter. 0 if there is none.
void PcKeepTyping(void);
int PcGetTypedChar(void);

// Whether the menu key was pressed since the last call. It isn't one of the GBA's
// buttons, so it works on screens where the Start Button does something else.
int PcMenuKeyPressed(void);

// For the pause menu. PcSaveState copies all of the game's memory: its variables,
// the GBA's memory and registers, and the state of the picture and sound.
// PcRestoreState puts it all back. Call both between frames, from the main loop.
void PcSaveState(void);
void PcRestoreState(void);
// Keeps a copy of the picture on the screen. While it is shown, it takes the place of
// the backdrop, multiplied by the backdrop's color. PcRestoreState stops showing it.
void PcFreezePicture(void);
void PcShowFrozenPicture(int show);

// Mouse control. Positions are in pixels on the GBA's screen, and the functions
// that return int return TRUE or FALSE, except PcMouseWheel.

// Whether the mouse points into a box, or a window. The latter also gives the
// position in the window.
int PcMouseInBox(int left, int top, int width, int height);
int PcMouseInWindow(int windowId, int *x, int *y);
void PcMouseGetPos(int *x, int *y);
// Call this each frame that a menu takes input, before it reads the buttons, with
// the item that the mouse points at or -1. Returns TRUE if the menu's cursor should
// move there. Also presses the A Button if the item was clicked.
int PcMouseSelect(int item, int current);
// Whether there was a click that nothing has used. This uses it.
int PcMouseClicked(void);
// Whether there was a right click, which then isn't also the B Button. If the game
// isn't ready for it, it stays for later.
int PcMouseRightClicked(int ready);
// Whether the left button is held down.
int PcMouseHeld(void);
// Finds the place on the map under the mouse, in pixels from the corner of the GBA's
// screen. It can be outside that screen. Returns FALSE if the mouse isn't on the map.
int PcMouseGetMapPos(int *x, int *y);
// Returns how far the wheel turned, positive for up. This uses it, so that it isn't
// also the d-pad.
int PcMouseWheel(void);
// Makes part of the screen press buttons when it is clicked in the next frame, such
// as the picture of an arrow.
void PcMouseAddButton(int left, int top, int width, int height, int buttons);
// Keeps this frame's click until the next PcMouseSelect. For menus that need some
// time to move their cursor before they can take the A Button.
void PcMouseWait(void);

#endif // GUARD_PC_PORT_H
