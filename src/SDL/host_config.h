#ifndef REVENGE_HOST_CONFIG_H
#define REVENGE_HOST_CONFIG_H

/* Load REVENGE.CFG beside the executable and select the original-game working
 * directory.  Returns nonzero on success. */
int SDLHost_ConfigureAssetDirectory(void);

/* The game folder the setup chose for this start (src/SDL/setup_host.cpp), handed over directly: used before
 * REVENGE_ASSET_DIRECTORY and REVENGE.CFG. */
void SDLHost_SetAssetDirectory(const char *folder);

#endif
