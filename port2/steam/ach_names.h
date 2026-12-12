/* The port's achievement ids (port2/runtime/achievements.c) -> Limited Run's Steam achievement names (Tomba.exe's
   strings).  Shared by the Steam hook (port2/steam/lrg_hook.c) and the Windows port (runtime/steam_win32.c). */
#ifndef TOMBI_ACH_NAMES_H
#define TOMBI_ACH_NAMES_H
static const char *const MAP[][2] = {
    {"fog", "ACH_BLOW_AWAY_THE_THICK_FOG"}, {"wise_man", "ACH_THE_100_YEAR_OLD_WISE_MAN"},
    {"dwarf_language", "ACH_BEGINNERS_DWARF_LANGUAGE"}, {"frog", "ACH_FROG_FRIEND"},
    {"seven_dwarves", "ACH_SEVEN_MISSING_DWARFS"}, {"laugh", "ACH_LAUGH"}, {"pout", "ACH_POUT"},
    {"power", "ACH_CIVILIZED_WORLD"}, {"race", "ACH_READY_SET_GO"}, {"phoenix", "ACH_RISE_AND_SHINE_OF_THE_PHOENIX"},
    {"animal_dash", "ACH_ANIMAL_DASH"}, {"swim", "ACH_BE_LIKE_WATER"}, {"dive", "ACH_DEEP_BLUE"},
    {"gold_medal", "ACH_GOLD_MEDAL_CHAMP"}, {"golden_items", "ACH_5_GOLDEN_ITEMS"}, {"pants", "ACH_SHRED_THREADS"},
    {"math_beads", "ACH_MATH_LESSONS"}, {"pump_rocks", "ACH_GREEN_THUMB"}, {"exp_red", "ACH_FIRE_FIGHTER"},
    {"exp_green", "ACH_WIND_WALKER"}, {"exp_blue", "ACH_WATER_DANCER"}, {"vitality", "ACH_CATS_NINE_LIVES"},
    {"all_events", "ACH_EVENTFUL_EVENING"}, {"pig_fire", "ACH_CAPTURE_FIRE_PIG"},
    {"pig_ghost", "ACH_CAPTURE_GHOST_PIG"}, {"pig_mouse", "ACH_CAPTURE_MOUSE_PIG"},
    {"pig_storm", "ACH_CAPTURE_STORM_PIG"}, {"pig_water", "ACH_CAPTURE_WATER_PIG"},
    {"pig_forest", "ACH_CAPTURE_FOREST_PIG"}, {"pig_jungle", "ACH_CAPTURE_JUNGLE_PIG"},
    {"pig_real", "ACH_CAPTURE_REAL_EVIL_PIG"},
};
#define NMAP ((int)(sizeof MAP / sizeof MAP[0]))
#endif
