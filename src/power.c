#include "game_internal.h"
#include "art.h"
#include "colors.h"
#include "serial.h"
#include "circuit_power.h"

#include <string.h>

typedef struct
{
    const char *const *names;
    const uint32_t *loads_kw;
    uint32_t count;
    uint32_t required_mask;
    uint32_t budget_kw;
} PowerConfig;

// The loads form a separate array so assembly can walk them in order.
static const char *const normal_circuit_names[] = {
    "Life Support", "Hydroponics", "Communications", "Laboratory"
};
static const uint32_t normal_loads_kw[] = {30, 20, 40, 10};

static const char *const hard_circuit_names[] = {
    "Life Support", "Hydroponics", "Communications", "Research Lab",
    "Thermal Regulation", "Auxiliary Lighting"
};
static const uint32_t hard_loads_kw[] = {30, 20, 40, 15, 25, 10};

static const PowerConfig power_configs[] = {
    [NORMAL] = {
        normal_circuit_names, normal_loads_kw,
        sizeof(normal_loads_kw) / sizeof(normal_loads_kw[0]),
        0x03u, 60  // Circuits 1 and 2.
    },
    [HARD] = {
        hard_circuit_names, hard_loads_kw,
        sizeof(hard_loads_kw) / sizeof(hard_loads_kw[0]),
        0x13u, 75  // Circuits 1, 2 and 5.
    }
};

// One bit per breaker. The panel and the assembly code both use this mask.
static bool parse_circuit_selection(const char *input, uint32_t count,
                                    uint32_t *selection)
{
    uint32_t mask = 0;

    while (*input == ' ')
    {
        ++input;
    }

    while (*input != '\0')
    {
        if (*input < '1' || (uint32_t)(*input - '1') >= count)
        {
            return false;
        }

        // Circuit numbers start at 1. Bits start at 0.
        uint32_t bit = 1u << (*input - '1');
        ++input;
        if ((*input != ' ' && *input != '\0') || (mask & bit) != 0u)
        {
            return false;
        }

        mask |= bit;
        while (*input == ' ')
        {
            ++input;
        }
    }

    if (mask == 0u)
    {
        return false;
    }

    // A bad entry leaves the previous selection in place.
    *selection = mask;
    return true;
}

static void show_power_puzzle(const Game *mission, const PowerConfig *config)
{
    serial_write(CLEAR_SCREEN);
    art_show_power_panel(mission->fuse_installed, mission->power_restored);
    show_oxygen(mission);
    serial_write("\r\nCircuit loads:\r\n");

    for (uint32_t i = 0; i < config->count; ++i)
    {
        uint32_t bit = 1u << i;

        serial_write((mission->selected_circuits & bit) != 0u
            ? COLOR_GREEN "  [x] " COLOR_RESET
            : "  [ ] ");
        write_number(i + 1u);
        serial_write(". ");
        serial_write(config->names[i]);
        serial_write(" - ");
        write_number(config->loads_kw[i]);
        serial_write(" kW\r\n");
    }

    serial_write("\r\nTotal: ");
    write_number(circuit_total_load_kw(config->loads_kw, config->count,
                                       mission->selected_circuits));
    serial_write(" / ");
    write_number(config->budget_kw);
    serial_write(
        " kW\r\n"
        "[report] Read damage report    [toggle N] Flip one circuit\r\n"
        "Or enter a full selection with circuit numbers separated by spaces.\r\n"
        "  [submit] Apply selection    [back] Return to Hub\r\n"
        "  [M] Map    [I] Inventory    [A] A.R.I.A.  [use oxygen]\r\n\r\n"
    );
}

GameMode power_open(Game *mission)
{
    if (mission->player.collected_items[ITEM_FUSE])
    {
        // Keep the fuse installed even if the player leaves without restoring power.
        mission->fuse_installed = true;
    }

    if (mission->fuse_installed && !mission->power_restored)
    {
        mission->selected_circuits = 0;
        return PUZZLE;
    }

    serial_write(CLEAR_SCREEN);
    art_show_power_panel(mission->fuse_installed, mission->power_restored);

    if (mission->power_restored)
    {
        serial_write(COLOR_GREEN "\r\nPower is already restored." COLOR_RESET "\r\n");
    }
    else
    {
        serial_write(
            COLOR_AMBER "\r\nThe fuse socket is empty." COLOR_RESET "\r\n"
            "Check the supply rack in Storage Bay for a replacement.\r\n"
        );
    }

    wait_for_enter();
    return EXPLORATION;
}

static bool submit_power_selection(Game *mission, const PowerConfig *config)
{
    if (mission->selected_circuits == 0u)
    {
        serial_write(COLOR_AMBER "Select circuits before submitting." COLOR_RESET "\r\n");
        return false;
    }

    uint32_t total = circuit_total_load_kw(config->loads_kw, config->count,
                                           mission->selected_circuits);
    if (total > config->budget_kw)
    {
        serial_write(COLOR_LIGHT_RED "Rejected: ");
        write_number(total);
        serial_write(" kW exceeds the ");
        write_number(config->budget_kw);
        serial_write(" kW budget." COLOR_RESET "\r\n");
        return false;
    }

    // Extra circuits are allowed if all required ones fit in the budget.
    if ((mission->selected_circuits & config->required_mask) != config->required_mask)
    {
        serial_write(
            COLOR_LIGHT_RED "Rejected: a required circuit is off." COLOR_RESET "\r\n"
        );
        return false;
    }

    mission->power_restored = true;
    mission->selected_circuits = 0;
    serial_write(CLEAR_SCREEN);
    art_show_power_panel(mission->fuse_installed, mission->power_restored);
    serial_write(COLOR_GREEN "\r\nPower restored. Accepted load: ");
    write_number(total);
    serial_write(" kW." COLOR_RESET "\r\n");
    return true;
}

static void show_damage_report(Difficulty difficulty)
{
    serial_write(COLOR_CYAN "DAMAGE REPORT" COLOR_RESET "\r\n"
                 "Crew quarters: air circulation has stopped.\r\n"
                 "Grow beds: water supply is offline.\r\n");
    if (difficulty == HARD)
    {
        serial_write("Interior temperature is dropping. Keep pipes from freezing.\r\n");
    }
    serial_write("Restore the urgent systems within the available power budget.\r\n");
}

GameMode power_run(Game *mission)
{
    const PowerConfig *config = &power_configs[mission->player.difficulty];
    char input[32];

    show_power_puzzle(mission, config);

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
            // Leave the fuse in place and discard the unfinished selection.
            mission->selected_circuits = 0;
            return EXPLORATION;
        }

        if (strcmp(input, "report") == 0)
        {
            show_damage_report(mission->player.difficulty);
            continue;
        }

        if (strncmp(input, "toggle ", 7) == 0)
        {
            uint32_t circuit;
            if (parse_circuit_selection(input + 7, config->count, &circuit)
                && (circuit & (circuit - 1u)) == 0u)
            {
                // Flip just this breaker and keep the others as they were.
                mission->selected_circuits ^= circuit;
                show_power_puzzle(mission, config);
            }
            else
            {
                serial_write("Enter one circuit number after toggle.\r\n");
            }
            continue;
        }

        if (strcmp(input, "submit") == 0)
        {
            if (submit_power_selection(mission, config))
            {
                show_oxygen(mission);
                wait_for_enter();
                return EXPLORATION;
            }

            // Only charge oxygen if the player submitted at least one breaker.
            if (mission->selected_circuits != 0)
            {
                if (spend_puzzle_oxygen(mission))
                {
                    return GAME_OVER;
                }
                show_oxygen(mission);
            }
            continue;
        }

        if (parse_circuit_selection(input, config->count, &mission->selected_circuits))
        {
            show_power_puzzle(mission, config);
        }
        else
        {
            serial_write(
                COLOR_AMBER
                "Enter different circuit numbers separated by spaces, or use a command above."
                COLOR_RESET "\r\n"
            );
        }
    }
}
