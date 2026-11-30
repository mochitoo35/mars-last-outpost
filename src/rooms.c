#include "game_internal.h"
#include "colors.h"
#include "serial.h"
#include "art.h"
#include "inventory.h"

#include <string.h>

typedef struct
{
    const char *label;
    const char *command;
    RoomId destination;
} RoomExit;

typedef struct
{
    const char *title;
    const char *art;
    const char *arrival;
    const char *revisit;
    RoomExit exits[4];
    size_t exit_count;
} Room;

// List each room's exits in the order they appear on screen.
static const Room rooms[ROOM_COUNT] = {
    [ROOM_COMMAND_CENTER] = {
        .title = "COMMAND CENTER",
        .arrival = "Emergency lights flicker over the mission terminal.\r\n"
                   "The corridor to the Hub is lit by red floor markers.",
        .revisit = "The mission terminal hums as you step back inside.",
        .exits = {
            {"Follow the floor lights to the Central Hub", "go hub", ROOM_CENTRAL_HUB}
        },
        .exit_count = 1
    },
    [ROOM_CENTRAL_HUB] = {
        .title = "CENTRAL HUB",
        .arrival = "Dust has settled under the corridor signs.\r\n"
                   "An amber light blinks on the emergency power panel.\r\n"
                   "A green emergency lamp marks the Storage Bay.",
        .revisit = "The green lamp still marks Storage. The Comms corridor is dark.",
        .exits = {
            {"Return to the Command Center", "go command", ROOM_COMMAND_CENTER},
            {"Head down the dark corridor to Comms", "go comms", ROOM_COMMUNICATIONS},
            {"Cross to the Hydroponics Lab", "go hydro", ROOM_HYDROPONICS_LAB},
            {"Follow the green lamp to Storage Bay", "go storage", ROOM_STORAGE_BAY}
        },
        .exit_count = 4
    },
    [ROOM_STORAGE_BAY] = {
        .title = "STORAGE BAY",
        .art = ART_STORAGE_BAY,
        .arrival = "The green lamp flickers as you pass under it.\r\n"
                   "The storm shook several supply crates loose from their racks.",
        .revisit = "Dust lies between the shelves and the green lamp is still on.",
        .exits = {
            {"Follow the loading rails back to the Hub", "go hub", ROOM_CENTRAL_HUB}
        },
        .exit_count = 1
    },
    [ROOM_HYDROPONICS_LAB] = {
        .title = "HYDROPONICS LAB",
        .art = NULL,
        .arrival = "The air is warm and damp. Rows of plants sit under dark grow lights.\r\n"
                   "You hear water dripping from the pump housing.",
        .revisit = "Water is still dripping beneath the dark grow lights.",
        .exits = {
            {"Take the corridor back to the Hub", "go hub", ROOM_CENTRAL_HUB}
        },
        .exit_count = 1
    },
    [ROOM_COMMUNICATIONS] = {
        .title = "COMMUNICATIONS ROOM",
        .art = ART_COMMUNICATIONS,
        .arrival = "The antenna terminal glows in the dark.\r\n"
                   "The Earth link reads NO SIGNAL.",
        .revisit = "The terminal is still searching for Earth.",
        .exits = {
            {"Follow the wall lights back to the Hub", "go hub", ROOM_CENTRAL_HUB}
        },
        .exit_count = 1
    }
};

static void show_player_profile(const Player *player)
{
    serial_write("Astronaut:  ");
    serial_write(player->name);

    serial_write("\r\nSpecialty:  ");
    serial_write(player->specialty == ENGINEER
        ? COLOR_CYAN "Engineer" COLOR_RESET
        : COLOR_LAVENDER "Botanist" COLOR_RESET);

    serial_write("\r\nDifficulty: ");
    serial_write(player->difficulty == NORMAL
        ? COLOR_GREEN "Normal" COLOR_RESET
        : COLOR_LIGHT_RED "Hard" COLOR_RESET);

    serial_write("\r\n\r\n");
}

static void show_map_location(const Game *mission, RoomId room, const char *label)
{
    serial_write(label);
    if (mission->current_room == room)
    {
        serial_write(COLOR_GREEN " [P]" COLOR_RESET);
    }

    // The map shows items that are still in Storage Bay.
    if (room == ROOM_STORAGE_BAY)
    {
        for (size_t i = 0; i < ITEM_COUNT; ++i)
        {
            if (inventory_on_shelf(mission, i) > 0)
            {
                serial_write(" ");
                serial_write(storage_items[i].marker);
            }
        }
    }
    serial_write("\r\n");
}

void rooms_show_map(const Game *mission)
{
    serial_write(COLOR_CYAN "OUTPOST MAP" COLOR_RESET "\r\n\r\n");
    show_map_location(mission, ROOM_COMMAND_CENTER, "Command Center");
    serial_write("      |\r\n");
    show_map_location(mission, ROOM_CENTRAL_HUB, "  Central Hub");
    show_map_location(mission, ROOM_STORAGE_BAY, "      |-- Storage Bay");
    show_map_location(mission, ROOM_HYDROPONICS_LAB, "      |-- Hydroponics Lab");
    show_map_location(mission, ROOM_COMMUNICATIONS, "      '-- Communications Room");
    serial_write("\r\n[P] You are here\r\n");

    for (size_t i = 0; i < ITEM_COUNT; ++i)
    {
        if (inventory_on_shelf(mission, i) > 0)
        {
            serial_write(storage_items[i].marker);
            serial_write(" ");
            serial_write(storage_items[i].name);
            serial_write("\r\n");
        }
    }
}

static void show_room_option(char number, const char *label, const char *command)
{
    char prefix[] = "  1. ";
    prefix[2] = number;

    serial_write(prefix);
    serial_write(label);
    serial_write("  [" COLOR_CYAN);
    serial_write(command);
    serial_write(COLOR_RESET "]\r\n");
}

static bool has_controls_first(RoomId room)
{
    return room == ROOM_CENTRAL_HUB
        || room == ROOM_HYDROPONICS_LAB || room == ROOM_COMMUNICATIONS;
}

// Puzzle rooms reserve option 1 for the equipment.
static char room_exit_number(RoomId room, size_t index)
{
    return (char)((has_controls_first(room) ? '2' : '1') + index);
}

static char room_menu_number(RoomId room)
{
    // Use a fixed Main Menu number so it never takes over an empty shelf slot.
    switch (room)
    {
        case ROOM_CENTRAL_HUB:
            return '6';
        case ROOM_STORAGE_BAY:
            return (char)('2' + ITEM_COUNT);
        case ROOM_HYDROPONICS_LAB:
        case ROOM_COMMUNICATIONS:
            return '3';
        default:
            return '2';
    }
}

static void show_exploration_screen(const Game *mission, const Room *room)
{
    serial_write(CLEAR_SCREEN);
    serial_write(COLOR_CYAN);
    serial_write(room->title);
    serial_write(COLOR_RESET "\r\n--------------\r\n\r\n");
    if (mission->current_room == ROOM_CENTRAL_HUB)
    {
        art_show_central_hub(mission->fuse_installed, mission->power_restored);
    }
    else if (mission->current_room == ROOM_COMMAND_CENTER)
    {
        art_show_command_center(mission->power_restored);
    }
    else if (mission->current_room == ROOM_HYDROPONICS_LAB)
    {
        art_show_hydroponics(mission->hydro_restored);
    }
    else
    {
        serial_write(room->art);
    }
    if (mission->current_room == ROOM_STORAGE_BAY)
    {
        // Use the same shelf counts for the drawing and the map.
        art_show_storage_rack(inventory_on_shelf(mission, ITEM_FUSE) > 0,
                              inventory_on_shelf(mission, ITEM_TOOLKIT) > 0,
                              inventory_on_shelf(mission, ITEM_OXYGEN),
                              inventory_on_shelf(mission, ITEM_LOG) > 0);
    }
    serial_write("\r\n");
    show_player_profile(&mission->player);
    show_oxygen(mission);
    serial_write("\r\n");

    serial_write(COLOR_NARRATION);
    if (mission->current_room == ROOM_HYDROPONICS_LAB && mission->hydro_restored)
    {
        serial_write("The grow lights are on and water circulates beneath the plants.");
    }
    else
    {
        serial_write(mission->visited_rooms[mission->current_room]
            ? room->revisit
            : room->arrival);
    }
    serial_write(COLOR_RESET "\r\n");

    if (mission->current_room == ROOM_COMMAND_CENTER)
    {
        serial_write(COLOR_GREEN "A.R.I.A. is online." COLOR_RESET "\r\n");
    }
    else if (mission->current_room == ROOM_CENTRAL_HUB && mission->power_restored)
    {
        serial_write(COLOR_GREEN "Emergency power is back online." COLOR_RESET "\r\n");
    }

    serial_write("\r\n");
    if (mission->current_room == ROOM_CENTRAL_HUB)
    {
        show_room_option('1', "Open the emergency power panel", "inspect power");
    }
    else if (mission->current_room == ROOM_HYDROPONICS_LAB)
    {
        show_room_option('1', "Open the hydroponics controls", "repair hydro");
    }
    else if (mission->current_room == ROOM_COMMUNICATIONS)
    {
        show_room_option('1', "Operate Array", "operate array");
    }

    for (size_t i = 0; i < room->exit_count; ++i)
    {
        show_room_option(room_exit_number(mission->current_room, i),
                         room->exits[i].label, room->exits[i].command);
    }

    if (mission->current_room == ROOM_STORAGE_BAY)
    {
        for (size_t i = 0; i < ITEM_COUNT; ++i)
        {
            if (inventory_on_shelf(mission, i) > 0 || inventory_carried(mission, i) > 0)
            {
                // Keep each item's number even when another slot empties.
                show_room_option((char)('2' + i), storage_items[i].name,
                                 storage_items[i].command);
            }
        }
    }

    show_room_option(room_menu_number(mission->current_room), "Return to Main Menu", "menu");
    serial_write("\r\n  [M] Map    [I] Inventory    [A] A.R.I.A.    [use oxygen]\r\n\r\n");
}

GameMode rooms_run(Game *mission)
{
    const Room *room = &rooms[mission->current_room];
    char input[32];

    show_exploration_screen(mission, room);
    mission->visited_rooms[mission->current_room] = true;

    for (;;)
    {
        serial_write("> ");
        if (read_command(input, sizeof(input)))
        {
            if (open_global_view(mission, input))
            {
                return GLOBAL_INTERFACE;
            }

            // Check the whole input so a value like "12" cannot select option 1.
            char choice = input[0] != '\0' && input[1] == '\0' ? input[0] : '\0';
            if (choice == room_menu_number(mission->current_room) || strcmp(input, "menu") == 0)
            {
                return MAIN_MENU;
            }

            for (size_t i = 0; i < room->exit_count; ++i)
            {
                if (choice == room_exit_number(mission->current_room, i) || strcmp(input, room->exits[i].command) == 0)
                {
                    mission->current_room = room->exits[i].destination;
                    // Check the tank before drawing the destination room.
                    if (spend_move_oxygen(mission))
                    {
                        return GAME_OVER;
                    }
                    return EXPLORATION;
                }
            }

            if (mission->current_room == ROOM_CENTRAL_HUB
                && (choice == '1' || strcmp(input, "inspect power") == 0))
            {
                return power_open(mission);
            }

            if (mission->current_room == ROOM_HYDROPONICS_LAB
                && (choice == '1' || strcmp(input, "repair hydro") == 0))
            {
                return hydroponics_open(mission);
            }

            if (mission->current_room == ROOM_COMMUNICATIONS
                && (choice == '1' || strcmp(input, "operate array") == 0))
            {
                return communications_open(mission);
            }

            if (mission->current_room == ROOM_STORAGE_BAY)
            {
                for (size_t i = 0; i < ITEM_COUNT; ++i)
                {
                    if ((inventory_on_shelf(mission, i) > 0 || inventory_carried(mission, i) > 0)
                        && (choice == (char)('2' + i)
                            || strcmp(input, storage_items[i].command) == 0))
                    {
                        inventory_inspect(mission, i);
                        return EXPLORATION;
                    }
                }
            }
        }

        serial_write(
            COLOR_AMBER "Use a number or a command shown above." COLOR_RESET "\r\n"
        );
    }
}
