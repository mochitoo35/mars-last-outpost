#ifndef CIRCUIT_POWER_H
#define CIRCUIT_POWER_H

#include <stdint.h>

// Each bit selects the load at the same index in loads_kw.
// Return the total in kW.
uint32_t circuit_total_load_kw(const uint32_t *loads_kw, uint32_t circuit_count, uint32_t selected_mask);

#endif
