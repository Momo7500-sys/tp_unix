#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <csignal>
#include <unistd.h>
#include <hiredis/hiredis.h>

volatile std::sig_atomic_t running = 1;

void signal_handler(int) {
    running = 0;
}


std::string get_hostname() {
    char name[256];
    gethostname(name, sizeof(name));
    return std::string(name);
}


long count_primes(long limit) {
    long count = 0;
    for (long n = 2; n <= limit; ++n) {
        bool prime = true;
        for (long d = 2; d * d <= n; ++d) {
            if (n % d == 0) {
                prime = false;
                break;
            }
        }
        if (prime) ++count;
    }
    return count;
}

int main() {
        struct sigaction sa{};
    sa.sa_handler = signal_handler;
    sigaction(SIGTERM, &sa, nullptr);
    sigaction(SIGINT, &sa, nullptr);

    std::string host = get_hostname();
    std::cout << "worker запущен в контейнере: " << host << std::endl;

    while (running) {
        redisContext* c = redisConnect("broker", 6379);
        if (c == nullptr || c->err) {
            if (c) redisFree(c);
            std::this_thread::sleep_for(std::chrono::seconds(2));
            continue;
        }

      
        redisReply* reply = (redisReply*)redisCommand(c, "BRPOP tasks_queue 5");
        if (reply && reply->type == REDIS_REPLY_ARRAY && reply->elements == 2) {
            std::string raw = reply->element[1]->str;
            size_t sep = raw.find(':');
            std::string task_id = raw.substr(0, sep);
            long limit = std::stol(raw.substr(sep + 1));

            std::cout << "[" << host << "] Обработка задачи " << task_id << " (N=" << limit << ")" << std::endl;
            long result = count_primes(limit);

            std::string done_msg = "DONE: " + std::to_string(result) + " primes (by worker: " + host + ")";
            freeReplyObject(redisCommand(c, "SET status:%s %s", task_id.c_str(), done_msg.c_str()));
        }

        if (reply) freeReplyObject(reply);
        redisFree(c);
    }
        std::cout << "Worker корректно завершил работу по сигналу." << std::endl;

    return 0;
}
