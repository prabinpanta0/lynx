# Lynx

A C++23 HTTP server with an interactive terminal UI for configuring the
listening socket before it starts serving.

Lynx is built from scratch on raw POSIX sockets — no HTTP framework. It has
its own socket wrapper, HTTP request parser, router with path parameters,
thread pool, and logger in a small `core` static library, plus a terminal
frontend (`lynx_server`) that drives it.

> **Status: work in progress.** The tree is mid-refactor (namespaces and the
> socket API are being migrated to `lynx::net` / `lynx::http` with
> `std::expected<>` error handling, replacing the older throwing API used by
> `main` and the TUI). As of this branch `main` does **not** compile — see
> [Known issues](#known-issues). The build, routes, and APIs below describe
> the intended design; the pieces named there exist in the tree but are not
> all wired together yet.

## Features

- **Raw-socket HTTP server** — own RAII socket wrapper (`socket`), `bind` /
  `listen` / blocking `accept`, with `std::expected<>`-based error reporting in
  the new API.
- **HTTP parsing** — incremental request parser (`parser`: request line,
  headers, body driven by `Content-Length`) producing a zero-copy `request`
  view (`method`, target, version, headers, body) with case-insensitive
  header lookup.
- **Routing** — `router` matches `METHOD + pattern` where `:name` segments
  capture path parameters, e.g. `/users/:id`. URI parsing splits path and
  query string (`?name=...` → `params` map).
- **Responses** — `http_response` builder: `set_status`, `set_header`,
  `set_body`, then `serialize()` to wire bytes. Unmatched routes get `404`,
  malformed requests get `400`.
- **Thread pool** — `utils::thread_pool` (`std::jthread` workers, queued
  tasks) dispatches each accepted connection in `main`.
- **Keep-alive** — connections loop per-request and close when the client
  sends `Connection: Close`.
- **Interactive TUI** — before listening, a terminal menu prompts for IP,
  port, and socket type (TCP/UDP), with defaults `0.0.0.0:8080` / TCP.
- **Logging** — timestamped, mutex-guarded log lines (`LOG` / `ERROR` /
  `WARNING`) to stdout via `std::println`.

## Routes (demo server in `src/main_tui.cpp`)

| Method | Path         | Description                                  |
|--------|--------------|----------------------------------------------|
| GET    | `/`          | Welcome page (`text/html`)                   |
| GET    | `/hello`     | `Hello, <name>!` — `name` from `?name=`, default `World` |
| GET    | `/users/:id` | Echoes the captured `id` path parameter      |
| POST   | `/users`     | Echoes the request body, responds `201`      |

Anything else → `404 Not Found: <uri>`.

## Building

### Requirements

- CMake ≥ 3.25
- A C++23 compiler with a complete C++23 standard library — the code uses
  `std::expected`, `std::print`, `std::jthread`, and concepts
  (e.g. GCC ≥ 14, or a recent Clang with libc++ ≥ 17)
- POSIX sockets (`pthread` is linked on Unix)
- Network access the first time you configure, so CMake can fetch Catch2
  for the tests (`FetchContent`, `tests/CMakeLists.txt`)

### CMake

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/lynx_server
```

On startup the TUI shows the current value of each setting and loops until
you choose **5. Done**:

```
--- Network Configuration ---
1. Set IP            [0.0.0.0]
2. Set Port          [8080]
3. Select Type       [TCP]
-----------------------------
4. Reset
5. Done
```

The server then prints `HTTP Server listening on <ip>:<port>` and serves
until killed. Try, from another terminal:

```sh
curl http://127.0.0.1:8080/
curl "http://127.0.0.1:8080/hello?name=Lynx"
curl http://127.0.0.1:8080/users/42
curl -X POST -d '{"name":"ada"}' http://127.0.0.1:8080/users
```

### Build options

| Option       | Default | Description                                       |
|--------------|---------|---------------------------------------------------|
| `BUILD_TUI`  | `ON`    | Build `lynx_server` (terminal UI executable)      |
| `BUILD_GUI`  | `OFF`   | Build `lynx_gui` (Qt 6 Widgets; sources not yet in tree) |

Install with `cmake --install build` (executables go to `bin/`).

### Nix

A Nix flake (`flake.nix` providing a package, `nix run`, and a dev shell)
lives on the **`nix/flake`** branch — merge it into `main` to use it:

```sh
nix run .            # build & run lynx_server
nix build .          # build into ./result
nix develop          # shell with cmake/ninja/compiler
```

## Tests

Tests use [Catch2](https://github.com/catchorg/Catch2) v3 (fetched by CMake)
and are registered with CTest:

```sh
cmake -S . -B build
cmake --build build -j
ctest --test-dir build
```

Existing test files cover `string_utils` (`tests/utils/test_string_utils.cpp`)
and the thread pool (`tests/utils/test_thread_pool.cpp`).

## Project layout

```
include/
  byte/endian.hpp          endian helpers
  http/
    http_types.hpp         method/version enums, headers/body views
    http_request.hpp       parsed request (zero-copy views)
    http_parser.hpp        incremental request parser
    http_response.hpp      response builder + serialization
    router.hpp             route table, :param pattern matching
    uri_parser.hpp         path/query splitting (parsed_uri)
    request_context.hpp    handler argument: request + params + uri
    mime.hpp               extension → MIME type table
    file_handler.hpp       (stub)
  net/
    socket.hpp             RAII socket (create/bind/listen/accept/send/recv)
    socket_config.hpp      domain/type/protocol + address (default 0.0.0.0:8080)
    socket_address.hpp     IPv4 address + validation
    endpoint.hpp           ip:port endpoint (IPv4/IPv6) + conversions
    socket_type.hpp        socket domain/type/protocol enums, socket_error
    socket_error.hpp       socket_error + make_error()
    net_except.hpp         legacy exception type (pre-refactor API)
    connection.hpp         handle_http_client(): recv → parse → route → reply
    connection_stats.hpp   active/total connection counters
  ui/                      terminal UI (color, input, menu, term context)
  utils/
    thread_pool.hpp        jthread-based task pool
    logger.hpp             timestamped stdout logger
    string_utils.hpp       trim/split/case-insensitive compare/URL helpers
    function.hpp           small type-erased callable (std::function-like)
src/
  main_tui.cpp             entry point: TUI config, socket, routes, accept loop
  http/  net/  utils/  ui/ implementations for the headers above
tests/
  CMakeLists.txt           Catch2 unit_tests target
  utils/                   test_string_utils.cpp, test_thread_pool.cpp
CMakeLists.txt             core library + lynx_server (+ optional lynx_gui)
```

Notes:

- The `core` static library holds everything except the UI frontends, so the
  TUI (and future GUI) are thin shells over it.
- `include/tui/` + `src/tui/` duplicate `ui/` — the TUI sources were copied
  during the `ui`/`tui` directory rename; `CMakeLists.txt` builds `src/ui/`.
- Handlers are plain callables returning `http_response`:

```cpp
router_.add_route("GET", "/users/:id",
    [](const http::request_context& ctx) {
        http::http_response resp;
        resp.set_status(200);
        resp.set_body("User ID: " + ctx.params.at("id"));
        return resp;
    });
```

`ctx.request` is the parsed request, `ctx.params` the `:param` captures,
and `ctx.uri_info.params` the query-string parameters.

## How a request flows

```
main_tui.cpp
  └─ ui::terminal_ui::run()          prompt for ip/port/type
  └─ socket bind + listen            (default 0.0.0.0:8080, TCP)
  └─ accept loop ──► thread_pool.submit(...)
                        └─ net::handle_http_client()
                             ├─ recv loop → http::parser.feed()
                             ├─ parser.extract() → request
                             ├─ parse_uri() → path + query params
                             ├─ router.match(method, path)
                             │     └─ handler(request_context) → http_response
                             └─ response.serialize() → send()
```

## Known issues

As noted above, this checkout is mid-refactor and does not build yet:

- `CMakeLists.txt` lists `src/net/socket_address.cpp`, which does not exist,
  and `tests/CMakeLists.txt` references test files that are not in the tree
  (`test_http_parser.cpp`, `test_uri_parser.cpp`, `test_router.cpp`,
  `test_socket.cpp`, `test_mime.cpp`) — CMake generation fails on the
  missing sources.
- The new `lynx::net::socket` / `lynx::http` APIs (returning
  `std::expected<>`, enum-based methods) and the old throwing APIs used by
  `main_tui.cpp`, `connection.cpp`, and the TUI (`cfg.typ`, `net::Type`,
  `request.uri()`, …) are not yet reconciled, so compilation fails there too.
- `BUILD_GUI=ON` needs Qt 6 Widgets sources (`src/gui/…`, `src/main_gui.cpp`)
  that are not in the tree yet.

Fixing those means finishing the namespace/API migration; until then, treat
the build commands above as the target state, not a guarantee.

## License

No license file is present in the repository yet.
