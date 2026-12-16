#include "TaskController.h"

#include <drogon/orm/DbClient.h>
#include <drogon/orm/Exception.h>
#include <trantor/utils/Logger.h>

#include <algorithm>
#include <string>

namespace {
using namespace drogon;
using Callback = std::function<void(const HttpResponsePtr &)>;

HttpResponsePtr jsonError(HttpStatusCode code, const std::string &msg) {
    Json::Value body;
    body["error"] = msg;
    auto resp = HttpResponse::newHttpJsonResponse(body);
    resp->setStatusCode(code);
    return resp;
}

// Never leak DB internals to clients; log server-side, return generic 500.
void dbError(const orm::DrogonDbException &e, const Callback &cb) {
    LOG_ERROR << "db error: " << e.base().what();
    cb(jsonError(k500InternalServerError, "internal error"));
}

bool dbUnavailable(const Callback &cb) {
    if (app().getDbClient()) return false;
    LOG_ERROR << "no db client: check config db_clients / PostgreSQL build";
    cb(jsonError(k503ServiceUnavailable, "database unavailable"));
    return true;
}

Json::Value rowToJson(const orm::Row &r) {
    Json::Value t;
    t["id"] = static_cast<Json::Int64>(r["id"].as<long long>());
    t["title"] = r["title"].as<std::string>();
    t["done"] = r["done"].as<bool>();
    t["version"] = r["version"].as<int>();
    return t;
}

std::string trimmed(const std::string &s) {
    auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    auto e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

// Returns "" on success and fills title/done; else an error message.
std::string parseBody(const HttpRequestPtr &req, std::string &title, bool &done) {
    auto json = req->getJsonObject();
    if (!json || !(*json).isMember("title") || !(*json)["title"].isString())
        return "title (string) is required";
    title = trimmed((*json)["title"].asString());
    if (title.empty() || title.size() > 200)
        return "title must be 1-200 characters";
    done = (*json).isMember("done") && (*json)["done"].asBool();
    return "";
}

int clampParam(const HttpRequestPtr &req, const char *name, int fallback,
               int lo, int hi) {
    try {
        return std::clamp(std::stoi(req->getParameter(name)), lo, hi);
    } catch (...) {
        return fallback;
    }
}
}  // namespace

void TaskController::health(const HttpRequestPtr &, Callback &&cb) {
    if (dbUnavailable(cb)) return;
    app().getDbClient()->execSqlAsync(
        "SELECT 1", [cb](const orm::Result &) {
            Json::Value body; body["status"] = "ok";
            cb(HttpResponse::newHttpJsonResponse(body));
        },
        [cb](const orm::DrogonDbException &e) { dbError(e, cb); });
}

void TaskController::list(const HttpRequestPtr &req, Callback &&cb) {
    if (dbUnavailable(cb)) return;
    int limit = clampParam(req, "limit", 50, 1, 200);
    int offset = clampParam(req, "offset", 0, 0, 100000);
    app().getDbClient()->execSqlAsync(
        "SELECT id,title,done,version FROM tasks "
        "ORDER BY created_at DESC, id DESC LIMIT $1 OFFSET $2",
        [cb](const orm::Result &rows) {
            Json::Value arr(Json::arrayValue);
            for (const auto &r : rows) arr.append(rowToJson(r));
            Json::Value body; body["tasks"] = arr;
            cb(HttpResponse::newHttpJsonResponse(body));
        },
        [cb](const orm::DrogonDbException &e) { dbError(e, cb); },
        limit, offset);
}

void TaskController::get(const HttpRequestPtr &, Callback &&cb, long long id) {
    if (dbUnavailable(cb)) return;
    app().getDbClient()->execSqlAsync(
        "SELECT id,title,done,version FROM tasks WHERE id=$1",
        [cb](const orm::Result &rows) {
            if (rows.empty()) return cb(jsonError(k404NotFound, "not found"));
            cb(HttpResponse::newHttpJsonResponse(rowToJson(rows[0])));
        },
        [cb](const orm::DrogonDbException &e) { dbError(e, cb); }, id);
}

void TaskController::create(const HttpRequestPtr &req, Callback &&cb) {
    if (dbUnavailable(cb)) return;
    std::string title; bool done = false;
    if (auto err = parseBody(req, title, done); !err.empty())
        return cb(jsonError(k400BadRequest, err));
    app().getDbClient()->execSqlAsync(
        "INSERT INTO tasks(title,done) VALUES($1,$2) "
        "RETURNING id,title,done,version",
        [cb](const orm::Result &rows) {
            if (rows.empty())
                return cb(jsonError(k500InternalServerError, "internal error"));
            auto resp = HttpResponse::newHttpJsonResponse(rowToJson(rows[0]));
            resp->setStatusCode(k201Created);
            cb(resp);
        },
        [cb](const orm::DrogonDbException &e) { dbError(e, cb); },
        title, done);
}

void TaskController::update(const HttpRequestPtr &req, Callback &&cb,
                            long long id) {
    if (dbUnavailable(cb)) return;
    std::string title; bool done = false;
    if (auto err = parseBody(req, title, done); !err.empty())
        return cb(jsonError(k400BadRequest, err));
    // version increments on every write: clients can detect lost updates.
    app().getDbClient()->execSqlAsync(
        "UPDATE tasks SET title=$1, done=$2, version=version+1, "
        "updated_at=now() WHERE id=$3 RETURNING id,title,done,version",
        [cb](const orm::Result &rows) {
            if (rows.empty()) return cb(jsonError(k404NotFound, "not found"));
            cb(HttpResponse::newHttpJsonResponse(rowToJson(rows[0])));
        },
        [cb](const orm::DrogonDbException &e) { dbError(e, cb); },
        title, done, id);
}

void TaskController::remove(const HttpRequestPtr &, Callback &&cb,
                            long long id) {
    if (dbUnavailable(cb)) return;
    app().getDbClient()->execSqlAsync(
        "DELETE FROM tasks WHERE id=$1 RETURNING id",
        [cb](const orm::Result &rows) {
            if (rows.empty()) return cb(jsonError(k404NotFound, "not found"));
            Json::Value body; body["deleted"] = true;
            cb(HttpResponse::newHttpJsonResponse(body));
        },
        [cb](const orm::DrogonDbException &e) { dbError(e, cb); }, id);
}
