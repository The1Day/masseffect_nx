#ifndef ME_INPUT_H
#define ME_INPUT_H
#include "so_util.h"
void me_input_init(so_module *module);
void me_input_poll(void);
void me_input_reset(void);
int me_input_cursor_position(float *x, float *y);
#endif
