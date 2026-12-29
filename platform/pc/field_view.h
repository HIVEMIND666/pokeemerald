#ifndef GUARD_PC_FIELD_VIEW_H
#define GUARD_PC_FIELD_VIEW_H

// The wide map view. The game keeps running as if its screen were 240x160, and
// this supplies the map around that area to the picture processor.

// Enough for the largest frame, in metatiles
#define FIELD_COLS_LEFT 36 // to the left of the camera position
#define FIELD_ROWS_ABOVE 18
#define FIELD_COLS 88
#define FIELD_ROWS 50

enum
{
    FIELD_SOURCE_TILEMAP, // use the game's own tilemap in VRAM
    FIELD_SOURCE_VRAM,    // the entry below, with tiles and palettes in VRAM
    FIELD_SOURCE_OTHER,   // the first of the neighboring maps' tilesets
};

#define MAX_OTHER_LAYOUTS 8

struct FieldTile
{
    u16 entry;
    u8 source;
};

struct FieldView
{
    bool8 active;
    bool8 smallPage; // a battle or full-screen page is drawn small
    bool8 isMovie;
    bool8 fillInterface; // a full-screen effect is using the interface layer
    u8 tileOffsetX; // the tilemap position of the camera's corner
    u8 tileOffsetY;
    struct FieldTile tiles[3][FIELD_ROWS * 2][FIELD_COLS * 2]; // BG1 to BG3
};

// Tiles and colors of a neighboring map. NULL tiles are the same as in VRAM.
struct FieldLayoutGfx
{
    const u8 *tiles[2]; // primary and secondary tileset
    u16 palettes[NUM_PALS_TOTAL][16];
    bool8 ownPalette[NUM_PALS_TOTAL];
};

extern struct FieldView gPcFieldView;
extern struct FieldLayoutGfx gPcFieldLayouts[MAX_OTHER_LAYOUTS];

#endif // GUARD_PC_FIELD_VIEW_H
