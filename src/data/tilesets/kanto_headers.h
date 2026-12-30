// Made by tools/import_kanto/import_kanto.py

void InitTilesetAnim_KantoGeneral(void);
void InitTilesetAnim_KantoVermilionGym(void);

const struct Tileset gTileset_KantoBuilding =
{
    .isCompressed = TRUE,
    .isSecondary = FALSE,
    .tiles = gTilesetTiles_KantoBuilding,
    .palettes = gTilesetPalettes_KantoBuilding,
    .metatiles = gMetatiles_KantoBuilding,
    .metatileAttributes = gMetatileAttributes_KantoBuilding,
    .callback = NULL,
};

const struct Tileset gTileset_KantoGeneral =
{
    .isCompressed = TRUE,
    .isSecondary = FALSE,
    .tiles = gTilesetTiles_KantoGeneral,
    .palettes = gTilesetPalettes_KantoGeneral,
    .metatiles = gMetatiles_KantoGeneral,
    .metatileAttributes = gMetatileAttributes_KantoGeneral,
    .callback = InitTilesetAnim_KantoGeneral,
};

const struct Tileset gTileset_KantoBikeShop =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = gTilesetTiles_KantoBikeShop,
    .palettes = gTilesetPalettes_KantoBikeShop,
    .metatiles = gMetatiles_KantoBikeShop,
    .metatileAttributes = gMetatileAttributes_KantoBikeShop,
    .callback = NULL,
};

const struct Tileset gTileset_KantoBurgledHouse =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = gTilesetTiles_KantoBurgledHouse,
    .palettes = gTilesetPalettes_KantoBurgledHouse,
    .metatiles = gMetatiles_KantoBurgledHouse,
    .metatileAttributes = gMetatileAttributes_KantoBurgledHouse,
    .callback = NULL,
};

const struct Tileset gTileset_KantoCave =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = gTilesetTiles_KantoCave,
    .palettes = gTilesetPalettes_KantoCave,
    .metatiles = gMetatiles_KantoCave,
    .metatileAttributes = gMetatileAttributes_KantoCave,
    .callback = NULL,
};

const struct Tileset gTileset_KantoCeruleanCity =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = gTilesetTiles_KantoCeruleanCity,
    .palettes = gTilesetPalettes_KantoCeruleanCity,
    .metatiles = gMetatiles_KantoCeruleanCity,
    .metatileAttributes = gMetatileAttributes_KantoCeruleanCity,
    .callback = NULL,
};

const struct Tileset gTileset_KantoCeruleanGym =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = gTilesetTiles_KantoCeruleanGym,
    .palettes = gTilesetPalettes_KantoCeruleanGym,
    .metatiles = gMetatiles_KantoCeruleanGym,
    .metatileAttributes = gMetatileAttributes_KantoCeruleanGym,
    .callback = NULL,
};

const struct Tileset gTileset_KantoDiglettsCave =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = gTilesetTiles_KantoDiglettsCave,
    .palettes = gTilesetPalettes_KantoDiglettsCave,
    .metatiles = gMetatiles_KantoDiglettsCave,
    .metatileAttributes = gMetatileAttributes_KantoDiglettsCave,
    .callback = NULL,
};

const struct Tileset gTileset_KantoFanClubDaycare =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = gTilesetTiles_KantoFanClubDaycare,
    .palettes = gTilesetPalettes_KantoFanClubDaycare,
    .metatiles = gMetatiles_KantoFanClubDaycare,
    .metatileAttributes = gMetatileAttributes_KantoFanClubDaycare,
    .callback = NULL,
};

const struct Tileset gTileset_KantoGenericBuilding1 =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = gTilesetTiles_KantoGenericBuilding1,
    .palettes = gTilesetPalettes_KantoGenericBuilding1,
    .metatiles = gMetatiles_KantoGenericBuilding1,
    .metatileAttributes = gMetatileAttributes_KantoGenericBuilding1,
    .callback = NULL,
};

const struct Tileset gTileset_KantoGenericBuilding2 =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = gTilesetTiles_KantoGenericBuilding2,
    .palettes = gTilesetPalettes_KantoGenericBuilding2,
    .metatiles = gMetatiles_KantoGenericBuilding2,
    .metatileAttributes = gMetatileAttributes_KantoGenericBuilding2,
    .callback = NULL,
};

const struct Tileset gTileset_KantoMart =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = gTilesetTiles_KantoMart,
    .palettes = gTilesetPalettes_KantoMart,
    .metatiles = gMetatiles_KantoMart,
    .metatileAttributes = gMetatileAttributes_KantoMart,
    .callback = NULL,
};

const struct Tileset gTileset_KantoMuseum =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = gTilesetTiles_KantoMuseum,
    .palettes = gTilesetPalettes_KantoMuseum,
    .metatiles = gMetatiles_KantoMuseum,
    .metatileAttributes = gMetatileAttributes_KantoMuseum,
    .callback = NULL,
};

const struct Tileset gTileset_KantoPewterCity =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = gTilesetTiles_KantoPewterCity,
    .palettes = gTilesetPalettes_KantoPewterCity,
    .metatiles = gMetatiles_KantoPewterCity,
    .metatileAttributes = gMetatileAttributes_KantoPewterCity,
    .callback = NULL,
};

const struct Tileset gTileset_KantoPewterGym =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = gTilesetTiles_KantoPewterGym,
    .palettes = gTilesetPalettes_KantoPewterGym,
    .metatiles = gMetatiles_KantoPewterGym,
    .metatileAttributes = gMetatileAttributes_KantoPewterGym,
    .callback = NULL,
};

const struct Tileset gTileset_KantoPokemonCenter =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = gTilesetTiles_KantoPokemonCenter,
    .palettes = gTilesetPalettes_KantoPokemonCenter,
    .metatiles = gMetatiles_KantoPokemonCenter,
    .metatileAttributes = gMetatileAttributes_KantoPokemonCenter,
    .callback = NULL,
};

const struct Tileset gTileset_KantoSeaCottage =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = gTilesetTiles_KantoSeaCottage,
    .palettes = gTilesetPalettes_KantoSeaCottage,
    .metatiles = gMetatiles_KantoSeaCottage,
    .metatileAttributes = gMetatileAttributes_KantoSeaCottage,
    .callback = NULL,
};

const struct Tileset gTileset_KantoUndergroundPath =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = gTilesetTiles_KantoUndergroundPath,
    .palettes = gTilesetPalettes_KantoUndergroundPath,
    .metatiles = gMetatiles_KantoUndergroundPath,
    .metatileAttributes = gMetatileAttributes_KantoUndergroundPath,
    .callback = NULL,
};

const struct Tileset gTileset_KantoVermilionCity =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = gTilesetTiles_KantoVermilionCity,
    .palettes = gTilesetPalettes_KantoVermilionCity,
    .metatiles = gMetatiles_KantoVermilionCity,
    .metatileAttributes = gMetatileAttributes_KantoVermilionCity,
    .callback = NULL,
};

const struct Tileset gTileset_KantoVermilionGym =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = gTilesetTiles_KantoVermilionGym,
    .palettes = gTilesetPalettes_KantoVermilionGym,
    .metatiles = gMetatiles_KantoVermilionGym,
    .metatileAttributes = gMetatileAttributes_KantoVermilionGym,
    .callback = InitTilesetAnim_KantoVermilionGym,
};

const struct Tileset gTileset_KantoViridianCity =
{
    .isCompressed = TRUE,
    .isSecondary = TRUE,
    .tiles = gTilesetTiles_KantoViridianCity,
    .palettes = gTilesetPalettes_KantoViridianCity,
    .metatiles = gMetatiles_KantoViridianCity,
    .metatileAttributes = gMetatileAttributes_KantoViridianCity,
    .callback = NULL,
};
