#pragma once
#define __no_inline_not_in_flash_func(name) name
#define __not_in_flash_func(name) name
unsigned get_core_num();
void multicore_lockout_start_blocking();
void multicore_lockout_end_blocking();
