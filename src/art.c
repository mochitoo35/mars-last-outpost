#include "art.h"
#include "colors.h"
#include "serial.h"

// Station exterior and menu panel.
const char ART_MAIN_MENU[] =
    "    .                 *                   .\r\n"
    "                                  \\       /        +------------------------+\r\n"
    "           .                       \\_____/         |   MARS: LAST OUTPOST   |\r\n"
    "                                      \\            +------------------------+\r\n"
    "      _________                  ______\\_          |                        |\r\n"
    "     /_/_/_/_/ |            _.-''        ''-._     |   1. New Game          |\r\n"
    "    /_/_/_/_/ _|          .'   ____________   '.   |   2. Continue          |\r\n"
    "         ||              /____/____________\\____\\  |   3. Quit              |\r\n"
    "      ___||_______      |  []  |  " COLOR_AMBER "AIRLOCK" COLOR_RESET "  | [] |  |                        |\r\n"
    "     /____________\\_____|______|____[ ]____|____|  +------------------------+\r\n"
    COLOR_RUST "__.-'____--_____.-'====='===================''-.__" COLOR_RESET "\r\n"
    COLOR_RUST "    ...   ------      ...      ..::..      ----" COLOR_RESET "\r\n"
    "\r\n";

// Command Center monitors and console.
void art_show_command_center(bool power_restored)
{
    serial_write(
        "   .--------------------.  .--------------------.  .-----------------.\r\n"
        "   | A.R.I.A.       " COLOR_GREEN "[o]" COLOR_RESET
        " |  | STATION TELEMETRY  |  | EARTH LINK      |\r\n"
        "   |     _/\\_/\\___      |  | POWER      "
    );
    serial_write(power_restored
        ? COLOR_GREEN "OK " COLOR_RESET
        : COLOR_AMBER "LOW" COLOR_RESET);
    serial_write(
        "     |  | " COLOR_LIGHT_RED "[ NO SIGNAL ]" COLOR_RESET "   |\r\n"
        "   |  __/         \\__   |  | O2         LEAK    |  | .....           |\r\n"
        "   '----------+---------'  '----------+---------'  '--------+--------'\r\n"
        "              |                       |                     |\r\n"
        "    ___________________________________________________________\r\n"
        "   /  [::] [::]   [00]      [====]     [::]   [00]        [::] \\\r\n"
        "  /_____________________________________________________________\\\r\n"
        "       ||                                               ||\r\n"
    );
}

// Central Hub corridor signs and power panel.
// The fuse and circuit lights change at different points.
void art_show_central_hub(bool fuse_installed, bool power_restored)
{
    serial_write(
        "   .-----------------------------------------------------------.\r\n"
        "   |   << STORAGE        ^ HYDROPONICS         COMMS >>        |\r\n"
        "   '-----------------------------------------------------------'\r\n"
        "       /|                        |                        |\\\r\n"
        "      / |                 _______|_______                 | \\\r\n"
        "     /__|________________|     POWER     |________________|__\\\r\n"
        "     |  |                | "
    );
    serial_write(power_restored
        ? COLOR_GREEN "[+][+]" COLOR_RESET
        : COLOR_AMBER "[!][!]" COLOR_RESET);
    serial_write(
        "[ ][ ]  |                |  |\r\n"
        "     |  |                |"
    );
    serial_write(fuse_installed
        ? "  " COLOR_GREEN "o[==]o" COLOR_RESET "  SET  "
        : "  o    o  FUSE ");
    serial_write(
        "|                |  |\r\n"
        "     |  |________________|_______________|________________|  |\r\n"
        "     | /     . .                                . .       \\  |\r\n"
        "     |/____________________________________________________\\ |\r\n"
    );
}

// Storage Bay racks and loading area.
const char ART_STORAGE_BAY[] =
    "   .---------------------------------------------.\r\n"
    "   | " COLOR_GREEN "[o]" COLOR_RESET "    STORAGE BAY   |  LOADING RAILS       |\r\n"
    "   |   [====] [====]      |                      |\r\n"
    "   |   [____]_[____]______|         [========]   |\r\n"
    "   |   [====] [====]      |         [        ]   |\r\n"
    "   | __[____]_[____]______|_________[________]__ |\r\n"
    "   '---------------------------------------------'\r\n";

// Hydroponics grow racks and circulation pump.
void art_show_hydroponics(bool restored)
{
    serial_write(
        "   .---------------------------------------------.\r\n"
        "   |    [--- GROW LIGHTS ---]      "
    );
    serial_write(restored
        ? COLOR_GREEN "[ GROWING ]" COLOR_RESET
        : COLOR_LIGHT_RED "[ OFFLINE ]" COLOR_RESET);
    serial_write(
        "   |\r\n"
        "   |      ,|,   ,|,   ,|,   ,|,                  |\r\n"
        "   |     [___] [___] [___] [___]    .-------.    |\r\n"
        "   |=====[___]=[___]=[___]=[___]====| PUMP  |    |\r\n"
        "   |                                '---o---'    |\r\n"
        "   '---------------------------------------------'\r\n"
    );
}

// Communications terminal and antenna readout.
const char ART_COMMUNICATIONS[] =
    "   .---------------------------------------------.\r\n"
    "   |   ARRAY CONTROL        EARTH LINK           |\r\n"
    "   |       \\     /          .------------.       |\r\n"
    "   |        \\___/           | " COLOR_LIGHT_RED "NO SIGNAL" COLOR_RESET "  |       |\r\n"
    "   |          |             '------------'       |\r\n"
    "   |      ____|____           [o] [o] [o]        |\r\n"
    "   '---------------------------------------------'\r\n";

// An empty slot still takes up eleven columns.
static void show_storage_slot(bool present, const char *art_row)
{
    serial_write(present ? art_row : "           ");
    serial_write("|");
}

// Open supply compartments.
void art_show_storage_rack(bool fuse, bool toolkit, unsigned int oxygen, bool log)
{
    static const char *const fuse_rows[] = {
        "           ",
        COLOR_AMBER " o-[~~~]-o " COLOR_RESET,
        "           "
    };
    static const char *const toolkit_rows[] = {
        COLOR_CYAN "    .-.    " COLOR_RESET,
        COLOR_CYAN " .--'-'--. " COLOR_RESET,
        COLOR_CYAN " '---+---' " COLOR_RESET
    };
    static const char *const oxygen_rows[] = {
        COLOR_GREEN "   _   _   " COLOR_RESET,
        COLOR_GREEN "  |O| |O|  " COLOR_RESET,
        COLOR_GREEN "  |_| |_|  " COLOR_RESET
    };
    static const char *const single_oxygen_rows[] = {
        COLOR_GREEN "     _     " COLOR_RESET,
        COLOR_GREEN "    |O|    " COLOR_RESET,
        COLOR_GREEN "    |_|    " COLOR_RESET
    };
    static const char *const log_rows[] = {
        " .---v---. ",
        " |== | ==| ",
        " '---^---' "
    };
    static const char border[] = "   +-----------+-----------+-----------+-----------+\r\n";

    serial_write(border);
    serial_write("   |   FUSE    |  TOOLKIT  |  OXYGEN   |    LOG    |\r\n");
    for (size_t row = 0; row < sizeof(fuse_rows) / sizeof(fuse_rows[0]); ++row)
    {
        serial_write("   |");
        show_storage_slot(fuse, fuse_rows[row]);
        show_storage_slot(toolkit, toolkit_rows[row]);
        show_storage_slot(oxygen > 0, oxygen == 1 ? single_oxygen_rows[row] : oxygen_rows[row]);
        show_storage_slot(log, log_rows[row]);
        serial_write("\r\n");
    }
    serial_write(border);
}

// Replacement fuse.
const char ART_FUSE[] =
    "          ____________________\r\n"
    "     ====| " COLOR_AMBER "   ~~~~~~~~   " COLOR_RESET " |====\r\n"
    "         |__________________|\r\n";

// Repair toolkit.
const char ART_TOOLKIT[] =
    "              .------.\r\n"
    "         _____|______|_____\r\n"
    "        |        [+]       |\r\n"
    "        |____[__]___[__]___|\r\n";

// Oxygen canister.
const char ART_OXYGEN_CANISTER[] =
    "               [==]\r\n"
    "            .--'  '--.\r\n"
    "            |   O2   |\r\n"
    "            |        |\r\n"
    "            '--------'\r\n";

// Emergency power panel and fuse socket.
void art_show_power_panel(bool fuse_installed, bool power_restored)
{
    serial_write(
        "   .--------------------------------------------------------.\r\n"
        "   |                 " COLOR_CYAN "EMERGENCY POWER PANEL" COLOR_RESET "                  |\r\n"
        "   |--------------------------------------------------------|\r\n"
        "   |    BUS A       BUS B            SERVICE BAY            |\r\n"
        "   |    [|||]       [|||]            .----------------.     |\r\n"
        "   |      |           |              |"
    );
    serial_write(fuse_installed
        ? COLOR_AMBER " o---[~~~~]---o " COLOR_RESET
        : " o            o ");
    serial_write(
        "|     |\r\n"
        "   |      '-----+-----'              '----------------'     |\r\n"
        "   |        [BREAKER]                FUSE: "
    );
    serial_write(fuse_installed
        ? COLOR_GREEN "INSTALLED" COLOR_RESET
        : COLOR_AMBER "EMPTY    " COLOR_RESET);
    serial_write(
        "        |\r\n"
        "   |                                                        |\r\n"
        "   |    "
    );
    serial_write(power_restored
        ? COLOR_GREEN "[+] CIRCUITS ONLINE " COLOR_RESET
        : COLOR_LIGHT_RED "[!] CIRCUITS OFFLINE" COLOR_RESET);
    serial_write(
        "                                |\r\n"
        "   '--------------------------------------------------------'\r\n"
    );
}

// Victory screen.
const char ART_VICTORY[] =
    COLOR_GREEN
    "   .-----------------------------------------------.\r\n"
    "   |          EARTH CONTACT ESTABLISHED            |\r\n"
    "   |                                               |\r\n"
    "   |       \\___/       .  .  .  .      .---.       |\r\n"
    "   |         |/                      /  .-' \\      |\r\n"
    "   |        _|_                     |   '--. |     |\r\n"
    "   |                                 \\______/      |\r\n"
    "   |   [OK] POWER   [OK] CROPS   [OK] EARTH LINK   |\r\n"
    "   '-----------------------------------------------'\r\n"
    COLOR_RESET "\r\n"
    "Earth: We read you, Last Outpost. Hold tight. Help is on the way.\r\n\r\n";

// Game Over screen.
const char ART_GAME_OVER[] =
    COLOR_LIGHT_RED "  +------------------------+\r\n"
    "  |       GAME OVER        |\r\n"
    "  |    OXYGEN DEPLETED     |\r\n"
    "  +------------------------+" COLOR_RESET "\r\n\r\n";
