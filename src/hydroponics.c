#include "game_internal.h"
#include "art.h"
#include "colors.h"
#include "serial.h"

#include <string.h>

GameMode hydroponics_open(Game *mission)
{
    serial_write(CLEAR_SCREEN);
    art_show_hydroponics(mission->hydro_restored);

    if (mission->hydro_restored)
    {
        serial_write("Hydroponics is already restored.\r\n");
    }
    else if (!mission->power_restored)
    {
        serial_write("Restore power at the Central Hub first.\r\n");
    }
    else if (!mission->player.collected_items[ITEM_TOOLKIT])
    {
        serial_write("Pick up the Repair Toolkit in the Storage Bay first.\r\n");
    }
    else
    {
        // Record the wiring repair separately from the startup sequence.
        mission->hydro_wiring_repaired = true;
        return PUZZLE;
    }

    wait_for_enter();
    return EXPLORATION;
}

static void show_hydroponics_controls(const Game *mission, bool hard, uint32_t steps)
{
    serial_write(CLEAR_SCREEN);
    art_show_hydroponics(false);
    show_oxygen(mission);
    if (mission->hydro_wiring_repaired)
    {
        serial_write(COLOR_GREEN "Pump wiring repaired." COLOR_RESET "\r\n\r\n");
    }

    serial_write(
        COLOR_CYAN "HYDROPONICS STARTUP" COLOR_RESET "\r\n"
        "  1. Enable nutrient injector\r\n"
        "  2. Open intake valve\r\n"
        "  3. Start circulation pump\r\n"
    );
    if (hard)
    {
        serial_write("  4. Engage filter\r\n");
    }
    serial_write("[inspect] Read equipment notes\r\n");
    serial_write("Progress: ");
    write_number(mission->hydro_step);
    serial_write(" / ");
    write_number(steps);
    serial_write("\r\n[M] Map  [I] Inventory  [A] A.R.I.A.  [use oxygen]  [back] Leave controls\r\n\r\n");
}

static void inspect_equipment(bool hard)
{
    serial_write(COLOR_CYAN "PUMP SERVICE NOTES" COLOR_RESET "\r\n"
                 "The pump burned out last time it ran with the intake shut.\r\n"
                 "The nutrient injector locks out when there is no water flow.\r\n");
    if (hard)
    {
        serial_write("Storm grit in the reserve tank. Keep the intake shut until the filter is engaged.\r\n");
    }
}

GameMode hydroponics_run(Game *mission)
{
    // Store each startup order as the key presses the player needs to enter.
    bool hard = mission->player.difficulty == HARD;
    const char *sequence = hard ? "4231" : "231";
    uint32_t steps = hard ? 4 : 3;
    char last_option = hard ? '4' : '3';
    char input[32];

    show_hydroponics_controls(mission, hard, steps);
    for (;;)
    {
        serial_write("> ");
        if (!read_command(input, sizeof(input)))
        {
            serial_write(COLOR_AMBER "Input is too long or could not be read." COLOR_RESET "\r\n");
            continue;
        }
        if (open_global_view(mission, input))
        {
            return GLOBAL_INTERFACE;
        }
        if (strcmp(input, "back") == 0)
        {
            // Discard the startup steps when the player backs out. The wiring stays repaired.
            mission->hydro_step = 0;
            return EXPLORATION;
        }

        if (strcmp(input, "inspect") == 0)
        {
            inspect_equipment(hard);
            continue;
        }

        if (input[0] < '1' || input[0] > last_option || input[1] != '\0')
        {
            serial_write(COLOR_AMBER "Choose one control or use a command above." COLOR_RESET "\r\n");
            continue;
        }

        if (input[0] != sequence[mission->hydro_step])
        {
            // A control used out of order resets the startup sequence.
            mission->hydro_step = 0;
            if (spend_puzzle_oxygen(mission))
            {
                return GAME_OVER;
            }
            show_hydroponics_controls(mission, hard, steps);
            serial_write(COLOR_LIGHT_RED "Wrong order. Startup sequence reset." COLOR_RESET "\r\n");
            continue;
        }

        ++mission->hydro_step;
        if (mission->hydro_step == steps)
        {
            mission->hydro_restored = true;
            serial_write(CLEAR_SCREEN);
            art_show_hydroponics(true);
            serial_write(COLOR_GREEN "Hydroponics restored." COLOR_RESET "\r\n");
            show_oxygen(mission);
            wait_for_enter();
            return EXPLORATION;
        }

        show_hydroponics_controls(mission, hard, steps);
    }
}
