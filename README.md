# Drogon Tasks API

Small C++17 REST API on [Drogon](https://github.com/drogonframework/drogon)
with PostgreSQL, built as a backend showcase project. Async, parameterized
SQL throughout (no string-built queries).

## Endpoints
- `GET /healthz` - liveness + DB check (`SELECT 1`)
- `GET /tasks?limit=50&offset=0` - paginated list (limit capped at 200)
- `GET /tasks/{id}`
- `POST /tasks` - `{"title": "...", "done": false}` -> 201
- `PUT /tasks/{id}` - full replace; `version` increments every write so
  clients can detect lost updates
- `DELETE /tasks/{id}`

Errors are generic to clients (`{"error": "..."}`); DB details are logged
server-side only. Titles are trimmed and capped at 200 chars, also enforced
by a DB CHECK constraint.

## Run
Prereqs: Drogon 1.9 built **with PostgreSQL support**
(`-DBUILD_POSTGRESQL=ON` - linking libpq in the app is not enough, the ORM
client needs it), CMake >= 3.16, a PostgreSQL database.

```sh
psql "$DATABASE_URL" -f sql/schema.sql
cp config.json.example config.json   # set real credentials; gitignored
cmake -B build && cmake --build build
./build/tasks_api config.json        # binds 127.0.0.1:8080 by default
curl localhost:8080/healthz
curl -X POST localhost:8080/tasks -H 'Content-Type: application/json' \
     -d '{"title":"ship it"}'
```

## Status / honest limits
Starter-grade, not production: no auth yet, no TLS (put it behind a reverse
proxy), no automated tests yet. Next steps: JWT auth like the Nearby API,
endpoint smoke tests incl. boolean round-trip, CI build.
