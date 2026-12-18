#ifndef LOGIC_HPP
#define LOGIC_HPP

#include <linux/types.h>

#ifdef __cplusplus
extern "C" {
#endif

struct task_params {
    int id;
    int total_steps;
    unsigned int step_delay_ms;
};

void init_logic(int total_tasks);
void generate_task_params(int index, unsigned int rand_val, struct task_params *out);
void record_step_done(void);
void record_task_finished(bool cancelled);
int format_status_message(char *buffer, size_t max_len);
void get_final_stats(int *completed, int *cancelled, int *total);

#ifdef __cplusplus
}
#endif

#endif // LOGIC_HPP
