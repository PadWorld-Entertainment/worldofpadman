#pragma once

extern cvar_t *r_mode;
void R_SetWinMode(int mode, unsigned int width, unsigned int height, unsigned int hz);
void R_InitDisplayResolution(void);
