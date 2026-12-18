#ifndef LOGIC_HPP
#define LOGIC_HPP

#include <linux/types.h>

#ifdef __cplusplus
extern "C" {
#endif

int generate_proc_message(char *buffer, size_t max_len, long current_seconds);

#ifdef __cplusplus
}
#endif

#endif
