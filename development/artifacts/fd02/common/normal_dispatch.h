#ifndef MS2109_NORMAL_DISPATCH_H
#define MS2109_NORMAL_DISPATCH_H

#include <stdint.h>

/* C-level counterparts to CODE 0xD03A and CODE 0xD0FE. */
void dispatch_normal_command(uint8_t command);
void dispatch_post_command(uint8_t command);

#endif
