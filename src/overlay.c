#include "game_internal.h"
#include "colors.h"
#include "serial.h"
#include "inventory.h"

#include <string.h>

static void show_aria_hint(const Game *mission)
{
    const char *hint;

    // Check objectives in mission order so the hint points to the first unfinished repair.
    if (!mission->power_restored)
    {
        if (!mission->player.collected_items[ITEM_FUSE])
        {
            hint = "The green lamp still has power. Check the storage racks beyond it.";
        }
        else if (mission->current_room == ROOM_CENTRAL_HUB)
        {
            hint = "Read the damage report. Match each urgent problem to one of the circuit labels.";
        }
        else
        {
            hint = "The fuse fits the emergency panel in the Central Hub.";
        }
    }
    else if (!mission->hydro_restored)
    {
        if (!mission->player.collected_items[ITEM_TOOLKIT])
        {
            hint = "The pump wiring needs insulated tools. Check the Storage Bay.";
        }
        else if (mission->current_room == ROOM_HYDROPONICS_LAB)
        {
            hint = "Inspect the equipment. Figure out what each component needs before it can run.";
        }
        else
        {
            hint = "You have what you need to repair the pump in the Hydroponics Lab.";
        }
    }
    else
    {
        if (mission->current_room == ROOM_COMMUNICATIONS
            && mission->global_return_state == PUZZLE)
        {
            hint = mission->player.difficulty == HARD
                ? "Scan for the three-pulse return. Apply its offsets to the beacon readings."
                : "Scan for the three-pulse return. Use its elevation and adjust the beacon azimuth.";
        }
        else
        {
            hint = "Power and Hydroponics are back. The Communications Room is next.";
        }
    }

    serial_write(COLOR_AMBER "A.R.I.A. // MISSION ASSISTANCE" COLOR_RESET "\r\n\r\n");
    serial_write(hint);
    serial_write("\r\n");

    // Only show specialty hints inside a puzzle.
    if (mission->global_return_state != PUZZLE)
    {
        return;
    }

    if (mission->current_room == ROOM_CENTRAL_HUB && mission->player.specialty == ENGINEER)
    {
        serial_write("Engineer note: Add the loads for the problems in the report first. You can leave spare capacity.\r\n");
    }
    else if (mission->current_room == ROOM_HYDROPONICS_LAB
        && mission->player.specialty == BOTANIST)
    {
        serial_write("Botanist note: Trace the water from the intake to the nutrient feed.\r\n");
    }
}

bool open_global_view(Game *mission, const char *input)
{
    if (strcmp(input, "m") == 0 || strcmp(input, "map") == 0)
    {
        mission->active_view = MAP_VIEW;
    }
    else if (strcmp(input, "i") == 0 || strcmp(input, "inventory") == 0)
    {
        mission->active_view = INVENTORY_VIEW;
    }
    else if (strcmp(input, "a") == 0 || strcmp(input, "aria") == 0)
    {
        mission->active_view = ARIA_VIEW;
    }
    else if (strcmp(input, "use oxygen") == 0)
    {
        mission->active_view = OXYGEN_VIEW;
    }
    else
    {
        return false;
    }

    // Save the current state before the game switches to the overlay.
    mission->global_return_state = mission->state;
    return true;
}

GameMode overlay_run(Game *mission)
{
    serial_write(CLEAR_SCREEN);

    if (mission->active_view == MAP_VIEW)
    {
        rooms_show_map(mission);
    }
    else if (mission->active_view == INVENTORY_VIEW)
    {
        inventory_show(mission);
        serial_write("\r\nUse [use oxygen] from a room or puzzle to refill your tank.\r\n");
    }
    else if (mission->active_view == ARIA_VIEW)
    {
        show_aria_hint(mission);
    }
    else
    {
        use_oxygen_canister(mission);
    }

    wait_for_enter();
    return mission->global_return_state;
}
