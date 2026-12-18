#include "logic.hpp"

extern "C" int snprintf(char *buf, size_t size, const char *fmt, ...);

class WorkManager {
private:
    int total_tasks;
    int completed_tasks;
    int cancelled_tasks;
    int total_steps_executed;

public:
    void init(int count) {
        total_tasks = count;
        completed_tasks = 0;
        cancelled_tasks = 0;
        total_steps_executed = 0;
    }

    void create_params(int index, unsigned int rand_val, struct task_params *out) {
        out->id = index + 1;
        out->total_steps = 3 + (rand_val % 4); // От 3 до 6 этапов
        out->step_delay_ms = 1000 + ((rand_val >> 4) % 1001); // От 1000 до 2000 мс (>= 1 сек)
    }

    void add_step() {
        total_steps_executed++;
    }

    void finish_task(bool was_cancelled) {
        if (was_cancelled) {
            cancelled_tasks++;
        } else {
            completed_tasks++;
        }
    }

    int format_info(char *buffer, size_t max_len) const {
        int active = total_tasks - completed_tasks - cancelled_tasks;
        return snprintf(buffer, max_len,
                        "Всего задач: %d | Активно: %d | Завершено: %d | Отменено: %d | Этапов выполнено: %d\n",
                        total_tasks, active, completed_tasks, cancelled_tasks, total_steps_executed);
    }

    void get_stats(int *comp, int *canc, int *tot) const {
        *comp = completed_tasks;
        *canc = cancelled_tasks;
        *tot = total_tasks;
    }
};

static WorkManager manager;

extern "C" void init_logic(int total_tasks) {
    manager.init(total_tasks);
}

extern "C" void generate_task_params(int index, unsigned int rand_val, struct task_params *out) {
    manager.create_params(index, rand_val, out);
}

extern "C" void record_step_done(void) {
    manager.add_step();
}

extern "C" void record_task_finished(bool cancelled) {
    manager.finish_task(cancelled);
}

extern "C" int format_status_message(char *buffer, size_t max_len) {
    return manager.format_info(buffer, max_len);
}

extern "C" void get_final_stats(int *completed, int *cancelled, int *total) {
    manager.get_stats(completed, cancelled, total);
}
