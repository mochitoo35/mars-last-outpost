#include "inventory.h"
#include "art.h"
#include "colors.h"
#include "serial.h"

#define CARRY_LIMIT 7u
#define INITIAL_CANISTERS 2u

// Item names and weights. The map and shelf menus use this table too.
const StorageItem storage_items[ITEM_COUNT] = {
    [ITEM_FUSE] = {
        "Replacement Fuse", "inspect fuse", "[F]",
        "A spare fuse for the emergency power panel.", ART_FUSE, 2
    },
    [ITEM_TOOLKIT] = {
        "Repair Toolkit", "inspect toolkit", "[T]",
        "Insulated tools for repairing the hydroponics pump wiring.", ART_TOOLKIT, 3
    },
    [ITEM_OXYGEN] = {
        "Oxygen Canister", "inspect oxygen", "[O]",
        "One sealed canister from the emergency supplies.", ART_OXYGEN_CANISTER, 2
    },
    [ITEM_LOG] = {
        "Communications Log", "inspect log", "[L]",
        "A record of the antenna array's last calibration.", NULL, 1
    }
};

uint32_t inventory_carried(const Game *mission, size_t item)
{
    if (item == ITEM_OXYGEN)
    {
        return mission->oxygen_canisters;
    }
    if (item == ITEM_FUSE && mission->fuse_installed)
    {
        return 0;
    }
    return mission->player.collected_items[item] ? 1u : 0u;
}

uint32_t inventory_on_shelf(const Game *mission, size_t item)
{
    if (item == ITEM_OXYGEN)
    {
        // Subtract used canisters so they don't show up on the shelf again.
        return INITIAL_CANISTERS - mission->oxygen_canisters_used - mission->oxygen_canisters;
    }
    if (item == ITEM_FUSE && mission->fuse_installed)
    {
        return 0;
    }
    return mission->player.collected_items[item] ? 0u : 1u;
}

bool inventory_consume_canister(Game *mission)
{
    if (mission->oxygen_canisters == 0)
    {
        return false;
    }

    // Count used canisters separately so they can't go back on the shelf.
    --mission->oxygen_canisters;
    ++mission->oxygen_canisters_used;
    return true;
}

static uint32_t carried_weight(const Game *mission)
{
    uint32_t weight = 0;
    for (size_t i = 0; i < ITEM_COUNT; ++i)
    {
        weight += inventory_carried(mission, i) * storage_items[i].weight;
    }
    return weight;
}

static void show_weight(const Game *mission)
{
    serial_write("Carried weight: ");
    write_number(carried_weight(mission));
    serial_write(" / ");
    write_number(CARRY_LIMIT);
    serial_write(" kg\r\n");
}

void inventory_show(const Game *mission)
{
    serial_write(COLOR_CYAN "INVENTORY" COLOR_RESET "\r\n\r\n");
    show_weight(mission);
    if (carried_weight(mission) == 0)
    {
        serial_write("Your inventory is empty.\r\n");
        return;
    }

    for (size_t i = 0; i < ITEM_COUNT; ++i)
    {
        uint32_t count = inventory_carried(mission, i);
        if (count == 0)
        {
            continue;
        }

        serial_write("  - ");
        if (i == ITEM_OXYGEN)
        {
            serial_write("Oxygen canisters remaining: ");
            write_number(count);
        }
        else
        {
            serial_write(storage_items[i].name);
        }
        serial_write(" (");
        write_number(count * storage_items[i].weight);
        serial_write(" kg)\r\n");
    }
}

static void take_item(Game *mission, size_t index)
{
    const StorageItem *item = &storage_items[index];
    // Check the weight before changing either the pack or the shelf.
    uint32_t free_weight = CARRY_LIMIT - carried_weight(mission);
    if (inventory_on_shelf(mission, index) == 0)
    {
        serial_write("There are none left on the shelf.\r\n");
        return;
    }
    if (item->weight > free_weight)
    {
        serial_write(COLOR_AMBER "Too heavy. You only have " COLOR_RESET);
        write_number(free_weight);
        serial_write(" kg free. Put something back on the shelf first.\r\n");
        return;
    }

    if (index == ITEM_OXYGEN)
    {
        ++mission->oxygen_canisters;
    }
    else
    {
        mission->player.collected_items[index] = true;
    }
    serial_write(COLOR_GREEN "Picked up: " COLOR_RESET);
    serial_write(item->name);
    serial_write("\r\n");
}

static void return_item(Game *mission, size_t index)
{
    if (index == ITEM_OXYGEN)
    {
        --mission->oxygen_canisters;
    }
    else
    {
        mission->player.collected_items[index] = false;
    }

    serial_write("Returned to the shelf: ");
    serial_write(storage_items[index].name);
    serial_write("\r\n");
}

void inventory_inspect(Game *mission, size_t index)
{
    const StorageItem *item = &storage_items[index];
    bool carrying = inventory_carried(mission, index) > 0;
    serial_write(CLEAR_SCREEN);
    serial_write(COLOR_CYAN);
    serial_write(item->name);
    serial_write(COLOR_RESET "\r\n\r\n");
    if (item->art != NULL)
    {
        serial_write(item->art);
        serial_write("\r\n");
    }
    serial_write(COLOR_NARRATION);
    serial_write(item->description);
    serial_write(COLOR_RESET "\r\nWeight: ");
    write_number(item->weight);
    serial_write(" kg   On shelf: ");
    write_number(inventory_on_shelf(mission, index));
    serial_write("   Carried: ");
    write_number(inventory_carried(mission, index));
    serial_write("\r\n");
    show_weight(mission);
    serial_write("\r\n  1. Pick up\r\n  2. Back to Storage Bay\r\n");
    if (carrying)
    {
        serial_write("  3. Put one back on the shelf\r\n");
    }

    char choice = read_menu_choice(carrying ? '3' : '2');
    if (choice == '1')
    {
        take_item(mission, index);
    }
    else if (choice == '3')
    {
        return_item(mission, index);
    }
    else
    {
        return;
    }
    show_weight(mission);
    wait_for_enter();
}
