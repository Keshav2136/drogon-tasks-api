#pragma once
#include <drogon/HttpController.h>

class TaskController : public drogon::HttpController<TaskController> {
  public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(TaskController::health, "/healthz", drogon::Get);
    ADD_METHOD_TO(TaskController::list, "/tasks", drogon::Get);
    ADD_METHOD_TO(TaskController::get, "/tasks/{1}", drogon::Get);
    ADD_METHOD_TO(TaskController::create, "/tasks", drogon::Post);
    ADD_METHOD_TO(TaskController::update, "/tasks/{1}", drogon::Put);
    ADD_METHOD_TO(TaskController::remove, "/tasks/{1}", drogon::Delete);
    METHOD_LIST_END

    void health(const drogon::HttpRequestPtr &,
                std::function<void(const drogon::HttpResponsePtr &)> &&);
    void list(const drogon::HttpRequestPtr &,
              std::function<void(const drogon::HttpResponsePtr &)> &&);
    void get(const drogon::HttpRequestPtr &,
             std::function<void(const drogon::HttpResponsePtr &)> &&, long long);
    void create(const drogon::HttpRequestPtr &,
                std::function<void(const drogon::HttpResponsePtr &)> &&);
    void update(const drogon::HttpRequestPtr &,
                std::function<void(const drogon::HttpResponsePtr &)> &&, long long);
    void remove(const drogon::HttpRequestPtr &,
                std::function<void(const drogon::HttpResponsePtr &)> &&, long long);
};
