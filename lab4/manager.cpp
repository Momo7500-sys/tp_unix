#include <iostream>
#include <string>
#include <random>
#include <unistd.h>
#include <csignal>
#include <hiredis/hiredis.h>
#include "httplib.h"

httplib::Server* global_svr = nullptr;

void signal_handler(int) {
    if (global_svr) {
        global_svr->stop();
    }
}
std::string get_hostname() {
    char name[256];
    gethostname(name, sizeof(name));
    return std::string(name);
}

std::string generate_id() {
    static std::mt19937 rng(std::random_device{}());
    return std::to_string(rng());
}

redisContext* connect_redis() {
    redisContext* c = redisConnect("broker", 6379);
    if (c == nullptr || c->err) {
        std::cerr << "Ошибка подключения к Redis" << std::endl;
        return nullptr;
    }
    return c;
}

int main() {
    httplib::Server svr;
        global_svr = &svr;
    struct sigaction sa{};
    sa.sa_handler = signal_handler;
    sigaction(SIGTERM, &sa, nullptr);
    sigaction(SIGINT, &sa, nullptr);

    std::string host = get_hostname();

  
    svr.Post("/task", [&](const httplib::Request& req, httplib::Response& res) {
        std::string payload = req.body.empty() ? "100000" : req.body;
        std::string task_id = generate_id();

        redisContext* c = connect_redis();
        if (!c) {
            res.status = 500;
            res.set_content("Broker indisponible\n", "text/plain");
            return;
        }

       
        freeReplyObject(redisCommand(c, "SET status:%s PENDING", task_id.c_str()));
        freeReplyObject(redisCommand(c, "LPUSH tasks_queue %s:%s", task_id.c_str(), payload.c_str()));
        redisFree(c);

        std::string response = "Task ID: " + task_id + " (handled by manager: " + host + ")\n";
        res.set_content(response, "text/plain");
    });

   
    svr.Get(R"(/status/(\d+))", [&](const httplib::Request& req, httplib::Response& res) {
        std::string task_id = req.matches[1];
        redisContext* c = connect_redis();
        if (!c) {
            res.status = 500;
            return;
        }

        redisReply* reply = (redisReply*)redisCommand(c, "GET status:%s", task_id.c_str());
        std::string status = (reply && reply->str) ? reply->str : "NOT_FOUND";
        if (reply) freeReplyObject(reply);
        redisFree(c);

        res.set_content("Task " + task_id + " -> " + status + " (manager: " + host + ")\n", "text/plain");
    });

    std::cout << "Manager запущен в  " << host << " (port 8080)" << std::endl;
    svr.listen("0.0.0.0", 8080);
        std::cout << "Manager корректно завершил работу по сигналу." << std::endl;

    return 0;
}
