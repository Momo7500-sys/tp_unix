#include "logic.hpp"

extern "C" int snprintf(char *buf, size_t size, const char *fmt, ...);

class SessionCountdown {
private:
    long target_timestamp;

public:
    SessionCountdown(long target) : target_timestamp(target) {}

    long get_seconds_left(long current_time) const {
        if (current_time >= target_timestamp) {
            return 0;
        }
        return target_timestamp - current_time;
    }
};

extern "C" int generate_proc_message(char *buffer, size_t max_len, long current_seconds) {
    const long SESSION_START_UNIX = 1799539200L;

    SessionCountdown countdown(SESSION_START_UNIX);
    long remaining = countdown.get_seconds_left(current_seconds);

    if (remaining > 0) {
        return snprintf(buffer, max_len, "Осталось секунд до начала сессии: %ld\n", remaining);
    } else {
        return snprintf(buffer, max_len, "Сессия уже началась!\n");
    }
}
