#include "game.h"
#include "serial.h"
#include "art.h"
#include "colors.h"
#include "game_internal.h"

#include <string.h>

static GameMode game_handle_main_menu(Game *mission)
{
    serial_write(CLEAR_SCREEN);
    serial_write(ART_MAIN_MENU);

    for (;;)
    {
        switch (read_menu_choice('3'))
        {
            case '1':
                // Clear the previous mission before collecting the new character details.
                *mission = (Game){0};
                return CHARACTER_SETUP;

            case '2':
                if (mission->mission_active)
                {
                    return EXPLORATION;
                }

                serial_write(
                    COLOR_AMBER "No active mission to continue." COLOR_RESET "\r\n"
                );
                break;

            case '3':
                return EXIT;
        }
    }
}

static GameMode game_handle_character_setup(Game *mission)
{
    serial_write(CLEAR_SCREEN);
    serial_write(COLOR_CYAN "CHARACTER SETUP" COLOR_RESET "\r\n\r\n");

    for (;;)
    {
        serial_write("Enter astronaut name: ");

        if (serial_read_line(mission->player.name, sizeof(mission->player.name))
            && mission->player.name[0] != '\0')
        {
            break;
        }

        serial_write(
            COLOR_AMBER "Please enter a name with 1 to 31 characters." COLOR_RESET "\r\n"
        );
    }

    serial_write(
        "\r\nChoose your specialty:\r\n"
        "  1. " COLOR_CYAN "Engineer" COLOR_RESET
        " - bonus Power hint. Press A for A.R.I.A. in the puzzle.\r\n"
        "  2. " COLOR_LAVENDER "Botanist" COLOR_RESET
        " - bonus Hydroponics hint. Press A for A.R.I.A. in the puzzle.\r\n"
    );
    mission->player.specialty = read_menu_choice('2') == '1'
        ? ENGINEER
        : BOTANIST;

    serial_write(
        "\r\nChoose your difficulty:\r\n"
        "  1. " COLOR_GREEN "Normal" COLOR_RESET
        " - simpler puzzles and slower oxygen loss\r\n"
        "  2. " COLOR_LIGHT_RED "Hard" COLOR_RESET
        "   - tougher puzzles and faster oxygen loss\r\n"
    );
    mission->player.difficulty = read_menu_choice('2') == '1'
        ? NORMAL
        : HARD;

    return INTRODUCTION;
}

static GameMode game_handle_introduction(Game *mission)
{
    char input[8];

    serial_write(CLEAR_SCREEN);
    serial_write(
        COLOR_AMBER "A.R.I.A. // EMERGENCY BRIEFING" COLOR_RESET "\r\n"
        "-----------------------------\r\n"
        "\r\n"
        COLOR_NARRATION
        "Astronaut, a severe dust storm has damaged the outpost.\r\n"
        "Backup power is limited, hydroponics is offline, and\r\n"
        "we have lost contact with Earth.\r\n"
        "\r\n"
        "Restore power, repair hydroponics, and bring the\r\n"
        "communications array back online." COLOR_RESET "\r\n"
    );

    // Require a blank line to dismiss the briefing.
    for (;;)
    {
        serial_write("\r\nPress Enter to enter the Command Center.");

        if (serial_read_line(input, sizeof(input)) && input[0] == '\0')
        {
            break;
        }
    }

    mission->current_room = ROOM_COMMAND_CENTER;
    // Continue becomes available after the briefing.
    mission->mission_active = true;
    oxygen_reset(mission);
    return EXPLORATION;
}

void game_run(void)
{
    Game mission = {.state = MAIN_MENU};

    // Each handler returns the state to run next.
    for (;;)
    {
        switch (mission.state)
        {
            case MAIN_MENU:
                mission.state = game_handle_main_menu(&mission);
                break;

            case CHARACTER_SETUP:
                mission.state = game_handle_character_setup(&mission);
                break;

            case INTRODUCTION:
                mission.state = game_handle_introduction(&mission);
                break;

            case EXPLORATION:
                mission.state = rooms_run(&mission);
                break;

            case PUZZLE:
                // The current room tells us which puzzle to resume.
                if (mission.current_room == ROOM_HYDROPONICS_LAB)
                {
                    mission.state = hydroponics_run(&mission);
                }
                else if (mission.current_room == ROOM_COMMUNICATIONS)
                {
                    mission.state = communications_run(&mission);
                }
                else
                {
                    mission.state = power_run(&mission);
                }
                break;

            case GLOBAL_INTERFACE:
                mission.state = overlay_run(&mission);
                break;

            case GAME_OVER:
            case VICTORY:
                serial_write(CLEAR_SCREEN);
                if (mission.state == GAME_OVER)
                {
                    serial_write(ART_GAME_OVER);
                    show_oxygen(&mission);
                    serial_write("\r\nMission ended, ");
                }
                else
                {
                    serial_write(ART_VICTORY);
                    serial_write("Mission complete, ");
                }
                serial_write(mission.player.name);
                serial_write(".\r\n\r\n"
                             "  1. Play Again\r\n"
                             "  2. Return to Main Menu\r\n\r\n");
                mission = (Game){.state = read_menu_choice('2') == '1'
                    ? CHARACTER_SETUP : MAIN_MENU};
                break;

            case EXIT:
                serial_write("Terminal session ended.\r\n");
                return;
        }
    }
}
