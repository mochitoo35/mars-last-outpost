#include "game_internal.h"
#include "colors.h"
#include "serial.h"
#include "inventory.h"

// All oxygen amounts are measured in percentage points.
#define OXYGEN_MAX 100u
#define OXYGEN_NORMAL_MOVE_COST 15u
#define OXYGEN_HARD_MOVE_COST 17u
#define OXYGEN_NORMAL_PUZZLE_COST 10u
#define OXYGEN_HARD_PUZZLE_COST 15u
#define OXYGEN_CANISTER_REFILL 35u

void show_oxygen(const Game *mission)
{
    serial_write("Oxygen: [");
    // Each segment represents five percent of the tank.
    for (uint32_t level = 5; level <= OXYGEN_MAX; level += 5)
    {
        serial_write(mission->oxygen >= level ? "#" : "-");
    }
    serial_write("] ");
    write_number(mission->oxygen);
    serial_write("%\r\n");
}

// Stop at zero so the unsigned value doesn't wrap around.
static bool spend_oxygen(Game *mission, uint32_t amount)
{
    mission->oxygen = mission->oxygen > amount ? mission->oxygen - amount : 0;
    return mission->oxygen == 0;
}

// The puzzles call this after a wrong attempt. Bad input is free.
bool spend_puzzle_oxygen(Game *mission)
{
    uint32_t cost = mission->player.difficulty == HARD
        ? OXYGEN_HARD_PUZZLE_COST : OXYGEN_NORMAL_PUZZLE_COST;
    return spend_oxygen(mission, cost);
}

void use_oxygen_canister(Game *mission)
{
    if (mission->oxygen == OXYGEN_MAX)
    {
        serial_write("Your oxygen tank is already full.\r\n");
    }
    else if (!inventory_consume_canister(mission))
    {
        serial_write("You have no oxygen canisters. Check the Storage Bay.\r\n");
    }
    else
    {
        mission->oxygen += OXYGEN_CANISTER_REFILL;
        // A refill can only fill the space left in the tank.
        if (mission->oxygen > OXYGEN_MAX)
        {
            mission->oxygen = OXYGEN_MAX;
        }
        serial_write(COLOR_GREEN "Oxygen canister used." COLOR_RESET "\r\n");
    }
    show_oxygen(mission);
}

void oxygen_reset(Game *mission)
{
    mission->oxygen = OXYGEN_MAX;
}

bool spend_move_oxygen(Game *mission)
{
    uint32_t cost = mission->player.difficulty == HARD
        ? OXYGEN_HARD_MOVE_COST : OXYGEN_NORMAL_MOVE_COST;
    return spend_oxygen(mission, cost);
}
