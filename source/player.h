#pragma once
// The console owner's 3DS username (System Settings > Other Settings > Profile), which signs
// the elements they weave. Read once at startup.

// Reads the name (cfg service). "Unknown" if it can't be read or has no usable characters.
void player_init(void);
// The name as the game draws and saves it: at most WOVEN_BY_MAX characters.
const char* player_name(void);
