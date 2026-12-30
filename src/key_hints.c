#include "global.h"
#include "key_hints.h"
#include "text.h"
#include "window.h"

// The letters of the game's own pictures of buttons, such as START. They are 5 pixels
// high. Each row is a digit, with the leftmost pixel in the highest of the used bits.

struct TinyLetter
{
    char letter;
    u8 width;
    u8 rows[5];
};

static const struct TinyLetter sTinyLetters[] =
{
    {'A', 3, {2, 5, 7, 5, 5}}, {'B', 3, {6, 5, 6, 5, 6}}, {'C', 3, {3, 4, 4, 4, 3}}, {'D', 3, {6, 5, 5, 5, 6}},
    {'E', 3, {7, 4, 6, 4, 7}}, {'F', 3, {7, 4, 6, 4, 4}}, {'G', 3, {3, 4, 5, 5, 3}}, {'H', 3, {5, 5, 7, 5, 5}},
    {'I', 1, {1, 1, 1, 1, 1}}, {'J', 3, {1, 1, 1, 5, 2}}, {'K', 3, {5, 5, 6, 5, 5}}, {'L', 2, {2, 2, 2, 2, 3}},
    {'M', 5, {17, 27, 21, 17, 17}}, {'N', 4, {9, 13, 11, 9, 9}}, {'O', 3, {7, 5, 5, 5, 7}}, {'P', 3, {6, 5, 6, 4, 4}},
    {'Q', 4, {6, 9, 9, 10, 5}}, {'R', 3, {6, 5, 6, 5, 5}}, {'S', 3, {7, 4, 7, 1, 7}}, {'T', 3, {7, 2, 2, 2, 2}},
    {'U', 3, {5, 5, 5, 5, 7}}, {'V', 3, {5, 5, 5, 5, 2}}, {'W', 5, {17, 17, 21, 27, 17}}, {'X', 3, {5, 5, 2, 5, 5}},
    {'Y', 3, {5, 5, 2, 2, 2}}, {'Z', 3, {7, 1, 2, 4, 7}}, {'0', 3, {2, 5, 5, 5, 2}}, {'1', 2, {1, 3, 1, 1, 1}},
    {'2', 3, {6, 1, 2, 4, 7}}, {'3', 3, {6, 1, 2, 1, 6}}, {'4', 3, {5, 5, 7, 1, 1}}, {'5', 3, {7, 4, 6, 1, 6}},
    {'6', 3, {3, 4, 6, 5, 2}}, {'7', 3, {7, 1, 1, 2, 2}}, {'8', 3, {2, 5, 2, 5, 2}}, {'9', 3, {2, 5, 3, 1, 6}},
    {' ', 1, {0, 0, 0, 0, 0}},
};

// Same as in graphics/fonts/keypad_icons.png
#define CAP_COLOR    1
#define CAP_TEXT     2
#define CAP_SHADOW   3
#define CAP_TOP      4
#define CAP_ROWS     7
#define MAX_CAP_WIDTH 64

static const struct TinyLetter *GetTinyLetter(char c)
{
    u32 i;

    for (i = 0; i < ARRAY_COUNT(sTinyLetters); i++)
        if (sTinyLetters[i].letter == c)
            return &sTinyLetters[i];
    return &sTinyLetters[ARRAY_COUNT(sTinyLetters) - 1];
}

s32 GetTinyTextWidth(const char *text)
{
    s32 width = 0;

    for (; *text != '\0'; text++)
        width += GetTinyLetter(*text)->width + 1;
    return width > 0 ? width - 1 : 0;
}

static void SetTilePixel(u8 *tiles, u32 widthInTiles, s32 x, s32 y, u32 color)
{
    u8 *byte = &tiles[((y / 8) * widthInTiles + x / 8) * TILE_SIZE_4BPP + (y % 8) * 4 + (x % 8) / 2];

    *byte = (x % 2) ? (*byte & 0x0F) | (color << 4) : (*byte & 0xF0) | color;
}

void FillTilesRect(u8 *tiles, u32 widthInTiles, s32 x, s32 y, s32 width, s32 height, u32 color)
{
    s32 i, j;

    for (j = y; j < y + height; j++)
        for (i = x; i < x + width; i++)
            SetTilePixel(tiles, widthInTiles, i, j, color);
}

static void DrawTinyText(u8 *tiles, u32 widthInTiles, const char *text, s32 x, s32 y, u32 color)
{
    for (; *text != '\0'; text++)
    {
        const struct TinyLetter *letter = GetTinyLetter(*text);
        s32 i, j;

        for (j = 0; j < 5; j++)
            for (i = 0; i < letter->width; i++)
                if (letter->rows[j] & (1 << (letter->width - 1 - i)))
                    SetTilePixel(tiles, widthInTiles, x + i, y + j, color);
        x += letter->width + 1;
    }
}

void DrawKeyNameOnTiles(u8 *tiles, u32 widthInTiles, u32 action, s32 left, s32 right, s32 y, u32 color)
{
    const char *text = PcGetActionHint(action);
    char buffer[16];
    u32 length;

    for (length = 0; text[length] != '\0' && length < sizeof(buffer) - 1; length++)
        buffer[length] = text[length];
    buffer[length] = '\0';
    while (length != 0 && GetTinyTextWidth(buffer) > right - left)
        buffer[--length] = '\0';
    DrawTinyText(tiles, widthInTiles, buffer, left + (right - left - GetTinyTextWidth(buffer) + 1) / 2, y, color);
}

// The cap, its shadow, and a pixel of space
s32 GetKeyCapWidth(u32 action)
{
    s32 width = GetTinyTextWidth(PcGetActionHint(action)) + 4;

    return min(max(width, 7), MAX_CAP_WIDTH - 2) + 1;
}

s32 DrawKeyCap(u32 windowId, u32 action, s32 x, s32 y)
{
    ALIGNED(4) u8 tiles[MAX_CAP_WIDTH / 8 * 2 * TILE_SIZE_4BPP];
    s32 width = GetKeyCapWidth(action);
    s32 right = width - 2;
    const s32 bottom = CAP_TOP + CAP_ROWS - 1;

    CpuFill32(0, tiles, sizeof(tiles));
    FillTilesRect(tiles, MAX_CAP_WIDTH / 8, 0, CAP_TOP, right + 1, CAP_ROWS, CAP_COLOR);
    // Round corners, and a shadow on the right and below
    SetTilePixel(tiles, MAX_CAP_WIDTH / 8, 0, CAP_TOP, 0);
    SetTilePixel(tiles, MAX_CAP_WIDTH / 8, right, CAP_TOP, CAP_SHADOW);
    SetTilePixel(tiles, MAX_CAP_WIDTH / 8, 0, bottom, CAP_SHADOW);
    SetTilePixel(tiles, MAX_CAP_WIDTH / 8, right, bottom, CAP_SHADOW);
    FillTilesRect(tiles, MAX_CAP_WIDTH / 8, right + 1, CAP_TOP + 1, 1, CAP_ROWS - 2, CAP_SHADOW);
    FillTilesRect(tiles, MAX_CAP_WIDTH / 8, 1, bottom + 1, right - 1, 1, CAP_SHADOW);
    DrawTinyText(tiles, MAX_CAP_WIDTH / 8, PcGetActionHint(action),
                 (right + 1 - GetTinyTextWidth(PcGetActionHint(action)) + 1) / 2, CAP_TOP + 1, CAP_TEXT);
    BlitBitmapRectToWindow(windowId, tiles, 0, 0, MAX_CAP_WIDTH, 16, x, y, width, KEY_CAP_HEIGHT);
    return width;
}
