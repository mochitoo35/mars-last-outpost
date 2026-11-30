#include "game_internal.h"
#include "art.h"
#include "colors.h"
#include "serial.h"

#include <string.h>

#define EARTH_AZIMUTH 155u
#define EARTH_ELEVATION 30u
#define EARTH_FREQUENCY 2365u

GameMode communications_open(Game *mission)
{
    if (mission->power_restored && mission->hydro_restored)
    {
        return PUZZLE;
    }

    serial_write(CLEAR_SCREEN);
    serial_write(ART_COMMUNICATIONS);
    serial_write("\r\nArray locked. Restore Power and Hydroponics before transmitting.\r\n");
    wait_for_enter();
    return EXPLORATION;
}

// Check each digit as it comes in so a long number can't overflow.
static bool read_setting(const char **input, uint32_t max, uint32_t *value)
{
    const char *position = *input;
    while (*position == ' ')
    {
        ++position;
    }
    if (*position < '0' || *position > '9')
    {
        return false;
    }

    uint32_t number = 0;
    while (*position >= '0' && *position <= '9')
    {
        number = number * 10u + (uint32_t)(*position - '0');
        if (number > max)
        {
            return false;
        }
        ++position;
    }
    if (*position != ' ' && *position != '\0')
    {
        return false;
    }
    while (*position == ' ')
    {
        ++position;
    }
    // Leave the pointer at the next setting so align can read two numbers.
    *input = position;
    *value = number;
    return true;
}

static void show_array(const Game *mission)
{
    serial_write(CLEAR_SCREEN);
    serial_write(ART_COMMUNICATIONS);
    show_oxygen(mission);
    serial_write("\r\n" COLOR_CYAN "ARRAY SETTINGS" COLOR_RESET "\r\n");
    if (mission->antenna_aligned)
    {
        serial_write("Azimuth: ");
        write_number(mission->antenna_azimuth);
        serial_write("   Elevation: ");
        write_number(mission->antenna_elevation);
        serial_write("\r\n");
    }
    else
    {
        serial_write("Azimuth: --   Elevation: --\r\n");
    }

    serial_write("Frequency: ");
    if (mission->player.difficulty == NORMAL)
    {
        serial_write("Automatic\r\n");
    }
    else if (mission->radio_frequency == 0)
    {
        serial_write("--\r\n");
    }
    else
    {
        write_number(mission->radio_frequency);
        serial_write(" MHz\r\n");
    }

    serial_write("\r\n[scan] Read beacon   [align AZ EL] Set antenna angles\r\n");
    if (mission->player.difficulty == HARD)
    {
        serial_write("[tune MHz] Set frequency\r\n");
    }
    if (mission->player.collected_items[ITEM_LOG])
    {
        serial_write("[log] Read Communications Log\r\n");
    }
    serial_write("[transmit] Call Earth   [back] Leave controls\r\n"
                 "[M] Map  [I] Inventory  [A] A.R.I.A.  [use oxygen]\r\n\r\n");
}

// The scan shows both returns. The log or A.R.I.A. tells you which one is Earth.
static void scan_beacon(Difficulty difficulty)
{
    if (difficulty == NORMAL)
    {
        serial_write("BEACON: AZ 120 deg | RADIO: Automatic\r\n"
                     "Return A (2 pulses): 20 deg counterclockwise | EL 25 deg\r\n"
                     "Return B (3 pulses): 35 deg clockwise | EL 30 deg\r\n");
    }
    else
    {
        serial_write("BEACON REFERENCE: AZ 120 deg | EL 20 deg | CARRIER 2400 MHz\r\n"
                     "Return A (2 pulses): 20 deg counterclockwise, 5 deg higher, 20 MHz above carrier.\r\n"
                     "Return B (3 pulses): 35 deg clockwise, 10 deg higher, 35 MHz below carrier.\r\n");
    }
}

GameMode communications_run(Game *mission)
{
    bool hard = mission->player.difficulty == HARD;
    char input[32];

    show_array(mission);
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
            // Clear the entered settings only when the player leaves the array.
            mission->antenna_aligned = false;
            mission->radio_frequency = 0;
            return EXPLORATION;
        }
        if (strcmp(input, "scan") == 0)
        {
            scan_beacon(mission->player.difficulty);
        }
        else if (strcmp(input, "log") == 0 && mission->player.collected_items[ITEM_LOG])
        {
            serial_write(
                COLOR_AMBER "COMMUNICATIONS LOG // LAST CALIBRATION" COLOR_RESET "\r\n"
                "Earth relay sends three pulses per burst. Two pulses mark the local survey relay.\r\n"
                "Use the matching return from the current scan to set the array.\r\n"
            );
        }
        else if (strncmp(input, "align ", 6) == 0)
        {
            const char *settings = input + 6;
            uint32_t azimuth;
            uint32_t elevation;
            if (read_setting(&settings, 359, &azimuth)
                && read_setting(&settings, 90, &elevation) && *settings == '\0')
            {
                mission->antenna_azimuth = azimuth;
                mission->antenna_elevation = elevation;
                mission->antenna_aligned = true;
                show_array(mission);
            }
            else
            {
                serial_write("Enter two whole numbers: azimuth 0-359, elevation 0-90.\r\n");
            }
        }
        else if (hard && strncmp(input, "tune ", 5) == 0)
        {
            const char *setting = input + 5;
            uint32_t frequency;
            if (read_setting(&setting, 3000, &frequency) && *setting == '\0'
                && frequency >= 2000)
            {
                mission->radio_frequency = frequency;
                show_array(mission);
            }
            else
            {
                serial_write("Enter a whole frequency from 2000 to 3000 MHz.\r\n");
            }
        }
        // Check that all settings are present before treating this as an attempt.
        else if (strcmp(input, "transmit") == 0)
        {
            if (!mission->antenna_aligned || (hard && mission->radio_frequency == 0))
            {
                serial_write("Finish setting the array before transmitting.\r\n");
            }
            else if (mission->antenna_azimuth == EARTH_AZIMUTH
                && mission->antenna_elevation == EARTH_ELEVATION
                && (!hard || mission->radio_frequency == EARTH_FREQUENCY))
            {
                return VICTORY;
            }
            else
            {
                if (spend_puzzle_oxygen(mission))
                {
                    return GAME_OVER;
                }
                show_oxygen(mission);
                serial_write(COLOR_LIGHT_RED "No reply. Check the array settings." COLOR_RESET "\r\n");
            }
        }
        else
        {
            serial_write("Use a command shown above.\r\n");
        }
    }
}
