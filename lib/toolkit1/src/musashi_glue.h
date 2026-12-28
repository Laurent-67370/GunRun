/* From neogeorecomp by sp00nznet and Danilo P. da Silva's version of it (MIT). Modified by deaconblue5 for GunRun, December 2026. */
#ifndef MUSASHI_GLUE_H
#define MUSASHI_GLUE_H
int  mus_stopped(void);
void mus_clear_stopped(void);
void mus_set_stopped(void);
void mus_use_neo_cycles(void);
int  mus_base_cycles(unsigned opcode);
#endif
