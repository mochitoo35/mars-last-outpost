#ifndef GAME_INTERNAL_H
#define GAME_INTERNAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define CLEAR_SCREEN "\x1b[2J\x1b[H"

// Mission data shared by the game loop and puzzle screens.
typedef enum
{
    MAIN_MENU,
    CHARACTER_SETUP,
    INTRODUCTION,
    EXPLORATION,
    PUZZLE,
    GLOBAL_INTERFACE,
    VICTORY,
    GAME_OVER,
    EXIT
} GameMode;

typedef enum
{
    ENGINEER,
    BOTANIST
} Specialty;

typedef enum
{
    NORMAL,
    HARD
} Difficulty;

typedef enum
{
    ROOM_COMMAND_CENTER,
    ROOM_CENTRAL_HUB,
    ROOM_STORAGE_BAY,
    ROOM_HYDROPONICS_LAB,
    ROOM_COMMUNICATIONS,
    ROOM_COUNT
} RoomId;

typedef enum
{
    ITEM_FUSE,
    ITEM_TOOLKIT,
    ITEM_OXYGEN,
    ITEM_LOG,
    ITEM_COUNT
} ItemId;

typedef enum
{
    MAP_VIEW,
    INVENTORY_VIEW,
    ARIA_VIEW,
    OXYGEN_VIEW
} GlobalView;

typedef struct
{
    char name[32];
    Specialty specialty;
    Difficulty difficulty;
    // Track single-item pickups here. The inventory keeps a separate count for canisters.
    bool collected_items[ITEM_COUNT];
} Player;

typedef struct
{
    GameMode state;
    RoomId current_room;
    bool visited_rooms[ROOM_COUNT];
    // Remember which overlay is open and where to return when it closes.
    GlobalView active_view;
    GameMode global_return_state;
    Player player;

    // Continue can reopen a mission that is still in RAM.
    bool mission_active;
    uint32_t oxygen;
    uint32_t oxygen_canisters;
    uint32_t oxygen_canisters_used;
    bool fuse_installed;
    bool power_restored;
    bool hydro_wiring_repaired;
    bool hydro_restored;
    uint32_t hydro_step;
    // Keep the selection here so Map and Inventory can interrupt a puzzle.
    uint32_t selected_circuits;
    // Use a separate flag because zero degrees is a valid angle.
    bool antenna_aligned;
    uint32_t antenna_azimuth;
    uint32_t antenna_elevation;
    uint32_t radio_frequency;
} Game;

// Terminal input and display helpers.
char read_menu_choice(char last_choice);
void wait_for_enter(void);
bool read_command(char *input, size_t capacity);
void write_number(uint32_t value);

// Room navigation and shared gameplay screens.
GameMode rooms_run(Game *mission);
void rooms_show_map(const Game *mission);
bool open_global_view(Game *mission, const char *input);
GameMode overlay_run(Game *mission);

// Oxygen costs and refills.
void oxygen_reset(Game *mission);
void show_oxygen(const Game *mission);
bool spend_move_oxygen(Game *mission);
bool spend_puzzle_oxygen(Game *mission);
void use_oxygen_canister(Game *mission);

// Puzzle entry checks and input handlers.
GameMode power_open(Game *mission);
GameMode power_run(Game *mission);
GameMode hydroponics_open(Game *mission);
GameMode hydroponics_run(Game *mission);
GameMode communications_open(Game *mission);
GameMode communications_run(Game *mission);

#endif
