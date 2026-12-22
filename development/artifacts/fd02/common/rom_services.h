#ifndef MS2109_ROM_SERVICES_H
#define MS2109_ROM_SERVICES_H

#include <stdint.h>

/* C-callable wrappers around fixed functions in the built-in mask ROM. */
extern volatile __xdata __at (0xDE00) uint8_t rom_math_args[5];
void rom_math_five_to_timing(void);
void rom_run_command(uint8_t command);
void rom_video_mode_reset(void);
void rom_video_apply_timing(void);
void rom_video_load_default_table(void);
void rom_video_hardware_init(void);
void rom_video_process(void);

#endif
