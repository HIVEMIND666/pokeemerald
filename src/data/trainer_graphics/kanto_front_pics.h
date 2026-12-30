// Made by tools/import_kanto/import_kanto.py

static const u32 sKantoTrainerFrontPic_LeaderLtSurge[] = INCGFX_U32("graphics/trainers/front_pics/kanto/leader_lt_surge.png", ".4bpp.lz");
static const u32 sKantoTrainerPalette_LeaderLtSurge[] = INCGFX_U32("graphics/trainers/palettes/kanto/leader_lt_surge.pal", ".gbapal.lz");
static const u32 sKantoTrainerFrontPic_Sailor[] = INCGFX_U32("graphics/trainers/front_pics/kanto/sailor.png", ".4bpp.lz");
static const u32 sKantoTrainerPalette_Sailor[] = INCGFX_U32("graphics/trainers/palettes/kanto/sailor.pal", ".gbapal.lz");
static const u32 sKantoTrainerFrontPic_Engineer[] = INCGFX_U32("graphics/trainers/front_pics/kanto/engineer.png", ".4bpp.lz");
static const u32 sKantoTrainerPalette_Engineer[] = INCGFX_U32("graphics/trainers/palettes/kanto/engineer.pal", ".gbapal.lz");
static const u32 sKantoTrainerFrontPic_Gentleman[] = INCGFX_U32("graphics/trainers/front_pics/kanto/gentleman.png", ".4bpp.lz");
static const u32 sKantoTrainerPalette_Gentleman[] = INCGFX_U32("graphics/trainers/palettes/kanto/gentleman.pal", ".gbapal.lz");
static const u32 sKantoTrainerFrontPic_BugCatcher[] = INCGFX_U32("graphics/trainers/front_pics/kanto/bug_catcher.png", ".4bpp.lz");
static const u32 sKantoTrainerPalette_BugCatcher[] = INCGFX_U32("graphics/trainers/palettes/kanto/bug_catcher.pal", ".gbapal.lz");
static const u32 sKantoTrainerFrontPic_Picnicker[] = INCGFX_U32("graphics/trainers/front_pics/kanto/picnicker.png", ".4bpp.lz");
static const u32 sKantoTrainerPalette_Picnicker[] = INCGFX_U32("graphics/trainers/palettes/kanto/picnicker.pal", ".gbapal.lz");
static const u32 sKantoTrainerFrontPic_Camper[] = INCGFX_U32("graphics/trainers/front_pics/kanto/camper.png", ".4bpp.lz");
static const u32 sKantoTrainerPalette_Camper[] = INCGFX_U32("graphics/trainers/palettes/kanto/camper.pal", ".gbapal.lz");
static const u32 sKantoTrainerFrontPic_Gamer[] = INCGFX_U32("graphics/trainers/front_pics/kanto/gamer.png", ".4bpp.lz");
static const u32 sKantoTrainerPalette_Gamer[] = INCGFX_U32("graphics/trainers/palettes/kanto/gamer.pal", ".gbapal.lz");
static const u32 sKantoTrainerFrontPic_Youngster[] = INCGFX_U32("graphics/trainers/front_pics/kanto/youngster.png", ".4bpp.lz");
static const u32 sKantoTrainerPalette_Youngster[] = INCGFX_U32("graphics/trainers/palettes/kanto/youngster.pal", ".gbapal.lz");
static const u32 sKantoTrainerFrontPic_RivalEarly[] = INCGFX_U32("graphics/trainers/front_pics/kanto/rival_early.png", ".4bpp.lz");
static const u32 sKantoTrainerPalette_RivalEarly[] = INCGFX_U32("graphics/trainers/palettes/kanto/rival_early.pal", ".gbapal.lz");
static const u32 sKantoTrainerFrontPic_RocketGruntM[] = INCGFX_U32("graphics/trainers/front_pics/kanto/rocket_grunt_m.png", ".4bpp.lz");
static const u32 sKantoTrainerPalette_RocketGruntM[] = INCGFX_U32("graphics/trainers/palettes/kanto/rocket_grunt_m.pal", ".gbapal.lz");
static const u32 sKantoTrainerFrontPic_LeaderMisty[] = INCGFX_U32("graphics/trainers/front_pics/kanto/leader_misty.png", ".4bpp.lz");
static const u32 sKantoTrainerPalette_LeaderMisty[] = INCGFX_U32("graphics/trainers/palettes/kanto/leader_misty.pal", ".gbapal.lz");
static const u32 sKantoTrainerFrontPic_SwimmerM[] = INCGFX_U32("graphics/trainers/front_pics/kanto/swimmer_m.png", ".4bpp.lz");
static const u32 sKantoTrainerPalette_SwimmerM[] = INCGFX_U32("graphics/trainers/palettes/kanto/swimmer_m.pal", ".gbapal.lz");
static const u32 sKantoTrainerFrontPic_Lass[] = INCGFX_U32("graphics/trainers/front_pics/kanto/lass.png", ".4bpp.lz");
static const u32 sKantoTrainerPalette_Lass[] = INCGFX_U32("graphics/trainers/palettes/kanto/lass.pal", ".gbapal.lz");
static const u32 sKantoTrainerFrontPic_Hiker[] = INCGFX_U32("graphics/trainers/front_pics/kanto/hiker.png", ".4bpp.lz");
static const u32 sKantoTrainerPalette_Hiker[] = INCGFX_U32("graphics/trainers/palettes/kanto/hiker.pal", ".gbapal.lz");
static const u32 sKantoTrainerFrontPic_SuperNerd[] = INCGFX_U32("graphics/trainers/front_pics/kanto/super_nerd.png", ".4bpp.lz");
static const u32 sKantoTrainerPalette_SuperNerd[] = INCGFX_U32("graphics/trainers/palettes/kanto/super_nerd.pal", ".gbapal.lz");
static const u32 sKantoTrainerFrontPic_LeaderBrock[] = INCGFX_U32("graphics/trainers/front_pics/kanto/leader_brock.png", ".4bpp.lz");
static const u32 sKantoTrainerPalette_LeaderBrock[] = INCGFX_U32("graphics/trainers/palettes/kanto/leader_brock.pal", ".gbapal.lz");

static const union AnimCmd *const sAnims_Kanto[] = {
    sAnim_GeneralFrame0,
};

#define KANTO_TRAINER_PIC_COORDS \
    [TRAINER_PIC_KANTO_LEADER_LT_SURGE] = {.size = 8, .y_offset = 1}, \
    [TRAINER_PIC_KANTO_SAILOR] = {.size = 8, .y_offset = 1}, \
    [TRAINER_PIC_KANTO_ENGINEER] = {.size = 8, .y_offset = 1}, \
    [TRAINER_PIC_KANTO_GENTLEMAN] = {.size = 8, .y_offset = 1}, \
    [TRAINER_PIC_KANTO_BUG_CATCHER] = {.size = 8, .y_offset = 1}, \
    [TRAINER_PIC_KANTO_PICNICKER] = {.size = 8, .y_offset = 1}, \
    [TRAINER_PIC_KANTO_CAMPER] = {.size = 8, .y_offset = 1}, \
    [TRAINER_PIC_KANTO_GAMER] = {.size = 8, .y_offset = 1}, \
    [TRAINER_PIC_KANTO_YOUNGSTER] = {.size = 8, .y_offset = 1}, \
    [TRAINER_PIC_KANTO_RIVAL_EARLY] = {.size = 8, .y_offset = 1}, \
    [TRAINER_PIC_KANTO_ROCKET_GRUNT_M] = {.size = 8, .y_offset = 1}, \
    [TRAINER_PIC_KANTO_LEADER_MISTY] = {.size = 8, .y_offset = 1}, \
    [TRAINER_PIC_KANTO_SWIMMER_M] = {.size = 8, .y_offset = 1}, \
    [TRAINER_PIC_KANTO_LASS] = {.size = 8, .y_offset = 1}, \
    [TRAINER_PIC_KANTO_HIKER] = {.size = 8, .y_offset = 1}, \
    [TRAINER_PIC_KANTO_SUPER_NERD] = {.size = 8, .y_offset = 1}, \
    [TRAINER_PIC_KANTO_LEADER_BROCK] = {.size = 8, .y_offset = 1}, \

#define KANTO_TRAINER_PIC_SPRITES \
    TRAINER_SPRITE(KANTO_LEADER_LT_SURGE, sKantoTrainerFrontPic_LeaderLtSurge, TRAINER_PIC_SIZE), \
    TRAINER_SPRITE(KANTO_SAILOR, sKantoTrainerFrontPic_Sailor, TRAINER_PIC_SIZE), \
    TRAINER_SPRITE(KANTO_ENGINEER, sKantoTrainerFrontPic_Engineer, TRAINER_PIC_SIZE), \
    TRAINER_SPRITE(KANTO_GENTLEMAN, sKantoTrainerFrontPic_Gentleman, TRAINER_PIC_SIZE), \
    TRAINER_SPRITE(KANTO_BUG_CATCHER, sKantoTrainerFrontPic_BugCatcher, TRAINER_PIC_SIZE), \
    TRAINER_SPRITE(KANTO_PICNICKER, sKantoTrainerFrontPic_Picnicker, TRAINER_PIC_SIZE), \
    TRAINER_SPRITE(KANTO_CAMPER, sKantoTrainerFrontPic_Camper, TRAINER_PIC_SIZE), \
    TRAINER_SPRITE(KANTO_GAMER, sKantoTrainerFrontPic_Gamer, TRAINER_PIC_SIZE), \
    TRAINER_SPRITE(KANTO_YOUNGSTER, sKantoTrainerFrontPic_Youngster, TRAINER_PIC_SIZE), \
    TRAINER_SPRITE(KANTO_RIVAL_EARLY, sKantoTrainerFrontPic_RivalEarly, TRAINER_PIC_SIZE), \
    TRAINER_SPRITE(KANTO_ROCKET_GRUNT_M, sKantoTrainerFrontPic_RocketGruntM, TRAINER_PIC_SIZE), \
    TRAINER_SPRITE(KANTO_LEADER_MISTY, sKantoTrainerFrontPic_LeaderMisty, TRAINER_PIC_SIZE), \
    TRAINER_SPRITE(KANTO_SWIMMER_M, sKantoTrainerFrontPic_SwimmerM, TRAINER_PIC_SIZE), \
    TRAINER_SPRITE(KANTO_LASS, sKantoTrainerFrontPic_Lass, TRAINER_PIC_SIZE), \
    TRAINER_SPRITE(KANTO_HIKER, sKantoTrainerFrontPic_Hiker, TRAINER_PIC_SIZE), \
    TRAINER_SPRITE(KANTO_SUPER_NERD, sKantoTrainerFrontPic_SuperNerd, TRAINER_PIC_SIZE), \
    TRAINER_SPRITE(KANTO_LEADER_BROCK, sKantoTrainerFrontPic_LeaderBrock, TRAINER_PIC_SIZE), \

#define KANTO_TRAINER_PIC_PALETTES \
    TRAINER_PAL(KANTO_LEADER_LT_SURGE, sKantoTrainerPalette_LeaderLtSurge), \
    TRAINER_PAL(KANTO_SAILOR, sKantoTrainerPalette_Sailor), \
    TRAINER_PAL(KANTO_ENGINEER, sKantoTrainerPalette_Engineer), \
    TRAINER_PAL(KANTO_GENTLEMAN, sKantoTrainerPalette_Gentleman), \
    TRAINER_PAL(KANTO_BUG_CATCHER, sKantoTrainerPalette_BugCatcher), \
    TRAINER_PAL(KANTO_PICNICKER, sKantoTrainerPalette_Picnicker), \
    TRAINER_PAL(KANTO_CAMPER, sKantoTrainerPalette_Camper), \
    TRAINER_PAL(KANTO_GAMER, sKantoTrainerPalette_Gamer), \
    TRAINER_PAL(KANTO_YOUNGSTER, sKantoTrainerPalette_Youngster), \
    TRAINER_PAL(KANTO_RIVAL_EARLY, sKantoTrainerPalette_RivalEarly), \
    TRAINER_PAL(KANTO_ROCKET_GRUNT_M, sKantoTrainerPalette_RocketGruntM), \
    TRAINER_PAL(KANTO_LEADER_MISTY, sKantoTrainerPalette_LeaderMisty), \
    TRAINER_PAL(KANTO_SWIMMER_M, sKantoTrainerPalette_SwimmerM), \
    TRAINER_PAL(KANTO_LASS, sKantoTrainerPalette_Lass), \
    TRAINER_PAL(KANTO_HIKER, sKantoTrainerPalette_Hiker), \
    TRAINER_PAL(KANTO_SUPER_NERD, sKantoTrainerPalette_SuperNerd), \
    TRAINER_PAL(KANTO_LEADER_BROCK, sKantoTrainerPalette_LeaderBrock), \

#define KANTO_TRAINER_PIC_ANIMS \
    [TRAINER_PIC_KANTO_LEADER_LT_SURGE] = sAnims_Kanto, \
    [TRAINER_PIC_KANTO_SAILOR] = sAnims_Kanto, \
    [TRAINER_PIC_KANTO_ENGINEER] = sAnims_Kanto, \
    [TRAINER_PIC_KANTO_GENTLEMAN] = sAnims_Kanto, \
    [TRAINER_PIC_KANTO_BUG_CATCHER] = sAnims_Kanto, \
    [TRAINER_PIC_KANTO_PICNICKER] = sAnims_Kanto, \
    [TRAINER_PIC_KANTO_CAMPER] = sAnims_Kanto, \
    [TRAINER_PIC_KANTO_GAMER] = sAnims_Kanto, \
    [TRAINER_PIC_KANTO_YOUNGSTER] = sAnims_Kanto, \
    [TRAINER_PIC_KANTO_RIVAL_EARLY] = sAnims_Kanto, \
    [TRAINER_PIC_KANTO_ROCKET_GRUNT_M] = sAnims_Kanto, \
    [TRAINER_PIC_KANTO_LEADER_MISTY] = sAnims_Kanto, \
    [TRAINER_PIC_KANTO_SWIMMER_M] = sAnims_Kanto, \
    [TRAINER_PIC_KANTO_LASS] = sAnims_Kanto, \
    [TRAINER_PIC_KANTO_HIKER] = sAnims_Kanto, \
    [TRAINER_PIC_KANTO_SUPER_NERD] = sAnims_Kanto, \
    [TRAINER_PIC_KANTO_LEADER_BROCK] = sAnims_Kanto, \

