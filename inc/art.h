#ifndef ART_H
#define ART_H

#include <stdbool.h>

// Static terminal artwork.
extern const char ART_MAIN_MENU[];

extern const char ART_STORAGE_BAY[];
extern const char ART_COMMUNICATIONS[];
extern const char ART_VICTORY[];
extern const char ART_GAME_OVER[];

extern const char ART_FUSE[];
extern const char ART_TOOLKIT[];
extern const char ART_OXYGEN_CANISTER[];

void art_show_storage_rack(bool fuse, bool toolkit, unsigned int oxygen, bool log);

void art_show_command_center(bool power_restored);
void art_show_central_hub(bool fuse_installed, bool power_restored);
void art_show_hydroponics(bool restored);
void art_show_power_panel(bool fuse_installed, bool power_restored);

#endif
