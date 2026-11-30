#ifndef INVENTORY_H
#define INVENTORY_H

#include "game_internal.h"

typedef struct
{
    const char *name;
    const char *command;
    const char *marker;
    const char *description;
    const char *art;
    // Weight in kilograms for one item or one canister.
    uint32_t weight;
} StorageItem;

extern const StorageItem storage_items[ITEM_COUNT];

uint32_t inventory_carried(const Game *mission, size_t item);
uint32_t inventory_on_shelf(const Game *mission, size_t item);
bool inventory_consume_canister(Game *mission);
void inventory_show(const Game *mission);
void inventory_inspect(Game *mission, size_t index);

#endif
