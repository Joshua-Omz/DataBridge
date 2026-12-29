# Implementation Plan: Consolidate DataBridge onto Updated Architecture & Document Spec Discrepancies

## Goal Description

Realign the existing [DataBridge](file:///home/joshua101/Documents/400level%20folder/Projects/DataBridge) codebase with the updated **DataBridge — Project Governance & Architecture Guide** (`2026-12-29`), and complete the requested side quest to document every discrepancy between the former implementation and the newly clarified specification.

The core shift moves DataBridge from an offline-only local mock-receiver demo to a clean three-tier architecture where `libcurl` in the C engine posts directly to a configurable external HTTPS endpoint (default: `https://httpbin.org/post`), and Go acts strictly as an API orchestration backend without mocking HTTP exchanges.

```mermaid
flowchart LR
    FE["Frontend Client<br/>(frontend/)"] -->|"POST /api/run<br/>{input, mode, target, exchangeUrl}"| BE["Go Orchestration Backend<br/>(backend/main.go)"]
    BE -->|"exec (15s timeout)<br/>--in / --to / --validate / --exchange"| C["C11 Core Engine<br/>(engine/build/databridge)"]
    C -->|"libcurl HTTPS POST<br/>(5s connect / 10s total / TLS ON)"| EXT["External HTTPS Endpoint<br/>(https://httpbin.org/post)"]
```

---

## User Review Required

> [!IMPORTANT]
> **Removal of Go Mock Receiver (`/mock/receive` & `/mock/receipts`):** Per Section 1 and Section 5 of the updated guide, `backend/internal/bridge/receiver.go` and the `/mock/receive` + `/mock/receipts` endpoints will be **deleted**. HTTP exchange demonstrations will require internet access to reach `https://httpbin.org/post` (or another user-supplied external endpoint).

> [!WARNING]
> **Directory Consolidation (`dataBridge_c/` → `engine/`):** Aligning with Section 2 moves `examples/` and `demo.sh` to the repository root, renames `dataBridge_c/` to `engine/`, updates `.vscode/settings.json` (`cmake.sourceDirectory`), and updates `Dockerfile`, `compose.yaml`, and `README.md`. Stale artifacts (`dataBridge_c/databridge`, `dataBridge_c/data.txt`, `greeting.*`) and tutorial files (`practice/`) should be handled deliberately (see Open Questions).

---

## Open Questions

Please confirm your preferences on these four choices before execution:

1. **Engine Directory Name & Legacy Files:**
   - **(A) Strict spec layout (Recommended):** Rename `dataBridge_c/` → `engine/`, move `examples/` and `demo.sh` to `DataBridge/`, update `.vscode/settings.json`, remove unused `greeting.h/.c` and stale `dataBridge_c/databridge` + `dataBridge_c/data.txt`, and either move `practice/` to a root `practice/` folder or leave it outside `engine/`.
   - **(B) Keep `dataBridge_c/`:** Keep `dataBridge_c/` in place, note the naming difference in the discrepancy doc, and only apply code/contract updates.
2. **Frontend Layout:** Keep the modular `frontend/` split (`index.html`, `css/styles.css`, `js/app.js`, `js/api.js`, `js/samples.js` — zero CDNs, offline-ready) from your earlier modularity request, or collapse back into a single `frontend/index.html` as written in Section 2/6?
3. **Go Backend Layout:** Keep `backend/main.go` + `backend/internal/bridge/runner.go` (deleting `receiver.go`), or consolidate into a single `backend/main.go`?
4. **Discrepancy Doc Path & Filename Hygiene:**
   - Place the side-quest report at root `SPEC_DISCREPANCIES.md` (or `docs/SPEC_DISCREPANCIES.md`)?
   - Rename `filehandler.h/.c` → `file_handler.h/.c` to match Section 2 verbatim, or keep `filehandler.h/.c` and document it?

---

## Side Quest: Former Implementation vs. Newly Clarified Specification

A dedicated markdown document (`SPEC_DISCREPANCIES.md`) will formalize these 8 observed discrepancies:

| # | Area | Former Implementation (Observed) | Newly Clarified Specification | Planned Resolution |
| :--- | :--- | :--- | :--- | :--- |
| **1** | **Go Backend Role & Mock Receiver** | [receiver.go](file:///home/joshua101/Documents/400level%20folder/Projects/DataBridge/backend/internal/bridge/receiver.go) implements `POST /mock/receive` and `GET /mock/receipts`; [runner.go](file:///home/joshua101/Documents/400level%20folder/Projects/DataBridge/backend/internal/bridge/runner.go) hardcodes `--exchange http://127.0.0.1:<port>/mock/receive`. | Go is strictly an API orchestration backend; **no local mock HTTP receiver** exists. `libcurl` posts to an external HTTPS endpoint. | Delete `receiver.go` and `/mock/*` routes; pass user-supplied `exchangeUrl` (default `https://httpbin.org/post`). |
| **2** | **`POST /api/run` Request & Timeout** | [runner.go](file:///home/joshua101/Documents/400level%20folder/Projects/DataBridge/backend/internal/bridge/runner.go) accepts `{ input, mode, target }` with a **5-second** `context.WithTimeout`. | Accepts `{ input, mode, target, exchangeUrl }` with a **15-second** `context.WithTimeout` for external HTTPS requests. | Add `ExchangeURL` field to `RunRequest` with `https://httpbin.org/post` fallback; raise timeout to `15 * time.Second`. |
| **3** | **External HTTPS & `libcurl` Timeouts** | [exchange.c](file:///home/joshua101/Documents/400level%20folder/Projects/DataBridge/dataBridge_c/src/exchange.c) sets `CURLOPT_CONNECTTIMEOUT=3L`, `CURLOPT_TIMEOUT=5L`, no explicit `CURLOPT_SSL_VERIFYPEER`/`HOST` comments, and omits `libcurl` timing (`ms`). | Requires `CURLOPT_CONNECTTIMEOUT` (`5L`), `CURLOPT_TIMEOUT` (`10L`), TLS verification enabled (`1L`), HTTP code + body capture, and timing metadata on `stderr`. | Update `exchange.c` timeouts/TLS options, capture `CURLINFO_TOTAL_TIME_T` (ms), and return timing in `ExchangeResult`. |
| **4** | **`stderr` vs. `exchangeLog` Contract** | [main.c](file:///home/joshua101/Documents/400level%20folder/Projects/DataBridge/dataBridge_c/src/main.c) prints `[EXCHANGE] POST ...` and `[EXCHANGE] Receipt: ...` together on `stderr`; `runner.go` appends `Mock Receiver Receipt:`. | `stderr` reports `"HTTP 200 OK (412 ms) from <url>"`; `exchangeLog` holds the external server's JSON response body cleanly. | Emit distinct `[EXCHANGE_BODY]` or split response body in `runner.go` so `stderr` holds status/timing/warnings and `exchangeLog` holds the external response JSON. |
| **5** | **Frontend Control Bar** | [frontend/index.html](file:///home/joshua101/Documents/400level%20folder/Projects/DataBridge/frontend/index.html) lacks an Exchange Endpoint URL input; [api.js](file:///home/joshua101/Documents/400level%20folder/Projects/DataBridge/frontend/js/api.js) does not send `exchangeUrl`. | Top bar includes **Exchange Endpoint input** defaulting to `https://httpbin.org/post` (or `https://postman-echo.com/post`). | Add `#exchangeUrlInput` (enabled/visible in `exchange` mode or always visible with datalist presets) and wire it into `runBridge()`. |
| **6** | **Directory & Module Structure** | Root has `dataBridge_c/` (containing `examples/`, `demo.sh`, `practice/`, stale `databridge`, `data.txt`, `greeting.*`), modular `frontend/` (`css/`, `js/`), and modular `backend/` (`internal/bridge/`). | Spec shows `engine/`, root `examples/`, root `demo.sh`, single `backend/main.go`, single `frontend/index.html` (and `file_handler.h/.c` vs `filehandler.h/.c`). | Align layout per Open Questions 1–4 and record any intentional modularization deviations. |
| **7** | **CLI `--exchange` Default** | [main.c](file:///home/joshua101/Documents/400level%20folder/Projects/DataBridge/dataBridge_c/src/main.c) requires an argument after `--exchange` with no fallback URL doc/default. | Spec lists `--exchange <url>` with default `https://httpbin.org/post`. | Keep `--exchange <url>` strict in C (or support optional fallback if passed via `--exchange-default`), while backend/UI default to `https://httpbin.org/post`. |
| **8** | **Offline Demo vs. Cold-Start External Rehearsal** | Former guide planned Wi-Fi-off local mock demo; current Docker/UI test ran solely against `/mock/receive`. | Client loads offline (zero CDNs), while `libcurl` targets live external HTTPS (`https://httpbin.org/post`) and timeout/DNS errors are tested gracefully (exit `3`). | Add timeout/DNS failure checks in verification and update `demo.sh` + `README.md`. |

---

## Proposed Changes

### Side Quest: Specification Discrepancy Documentation

#### [NEW] SPEC_DISCREPANCIES.md
Document the historical evolution from the v1 Demo Contingency Guide to the v2 Governance & Architecture Guide (`2026-12-29`), detailing all 8 discrepancies, root causes, and resolution status.

---

### C Core Engine (`engine/` or `dataBridge_c/`)

#### [MODIFY] exchange.h & exchange.c
- Add `long elapsed_ms;` to `ExchangeResult` in `include/exchange.h`.
- Update `exchange_post()` in `src/exchange.c`:
  - `curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 5L);`
  - `curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);`
  - `curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);`
  - `curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);`
  - Measure total transfer time via `curl_easy_getinfo(curl, CURLINFO_TOTAL_TIME_T, &total_us)` → `result->elapsed_ms = (long)(total_us / 1000);`.
  - Ensure DNS, TLS, and timeout `CURLE_*` errors populate `result->error_msg` cleanly and return non-zero (mapped to exit code `3`).

#### [MODIFY] main.c
- Update `--exchange` logging on `stderr` to follow Section 5's clean format:
  - Status/timing line on `stderr`: `HTTP %ld OK (%ld ms) from %s\n`
  - External response body prefixed clearly (e.g. `[EXCHANGE_RESPONSE]\n%s\n` or single-line trimmed JSON/body marker) so `runner.go` cleanly separates status/timing (`stderr`) from echoed body (`exchangeLog`).
- Update `print_usage()` to show `(default: https://httpbin.org/post)` in `--exchange <url>` description.

#### [MODIFY] CMakeLists.txt & tests/
- If `dataBridge_c/` is renamed to `engine/`, keep `CMakeLists.txt` self-contained and clean `engine/build/` so CMake cache paths regenerate cleanly.
- Add unit/integration assertions in `tests/test_converter.c` (or CLI error checks) verifying invalid/unreachable exchange URLs and timeouts return exit `3`.

---

### Go API Orchestration Backend (`backend/`)

#### [DELETE] backend/internal/bridge/receiver.go
Remove all local HTTP mock receiver code (`Receiver`, `/mock/receive`, `/mock/receipts`).

#### [MODIFY] backend/internal/bridge/runner.go
- Update `RunRequest` to include `ExchangeURL string \`json:"exchangeUrl"\``.
- Remove `MockURL` and `*Receiver` dependency.
- Resolve binary path checking `../engine/build/databridge`, `./engine/build/databridge`, `../dataBridge_c/build/databridge`, etc.
- Set default timeout to `15 * time.Second`.
- When `mode == "exchange"`, validate `exchangeUrl` starts with `http://` or `https://` (defaulting to `https://httpbin.org/post` if empty) and pass `--exchange <exchangeUrl>`.
- Parse the response marker from `stderr` into `Response.ExchangeLog`, leaving clean status/timing + warnings in `Response.Stderr`, and format `Response.Command` as `./engine/build/databridge ...` (matching active path).

#### [MODIFY] backend/main.go
- Remove `receiver`, `mockURL`, `/mock/receive`, and `/mock/receipts` registrations.
- Update `Runner` initialization (`Timeout: 15 * time.Second`).

---

### Frontend Client (`frontend/`)

#### [MODIFY] frontend/index.html
Add an Exchange Endpoint URL text input (`#exchangeUrlInput`) with default value `https://httpbin.org/post` and `<datalist>` presets (`https://httpbin.org/post`, `https://postman-echo.com/post`) in `.controls`.

#### [MODIFY] frontend/css/styles.css
Style `#exchangeUrlInput` consistently with `select`/`.btn` controls (including disabled state when `mode !== "exchange"`).

#### [MODIFY] frontend/js/api.js & frontend/js/app.js
- Update `runBridge({ input, mode, target, exchangeUrl })` to send `exchangeUrl` in the `POST /api/run` JSON payload.
- Disable `#exchangeUrlInput` unless `currentMode === "exchange"`.
- Render `exchangeLog` cleanly in the collapsible inspector panel (formatting JSON response bodies nicely with `JSON.stringify(..., null, 2)` when valid JSON).

---

### Docker, Demo Script & Documentation

#### [MODIFY] Dockerfile, .dockerignore, compose.yaml, demo.sh, README.md
- Align `COPY` paths and `CMD` binary/example paths with consolidated repo layout (`engine/`, root `examples/`, root `demo.sh`).
- Ensure `ca-certificates` remains installed in `Dockerfile` runtime stage so `libcurl` TLS verification against `https://httpbin.org/post` succeeds inside the container.
- Add an optional external `--exchange https://httpbin.org/post` step and network/malformed error checks to `demo.sh` (keeping exit-code checks clear).
- Update `README.md` with the consolidated 3-tier architecture, `SPEC_DISCREPANCIES.md` reference, native run commands, and Docker instructions.

---

## Verification Plan

### Automated Tests
1. **C Build & CTest Suite:**
   ```bash
   cd engine && rm -rf build && cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure
   ```
2. **CLI Exit Codes & Streams:**
   - Valid convert (`--in examples/simple.json --to xml`) → exit `0`, pure XML on `stdout`.
   - Validate broken syntax (`--in examples/broken_syntax.json --validate`) → exit `2`, structured `[ERROR]` on `stderr`.
   - Missing input (`--in examples/missing.json`) → exit `1`.
   - Unreachable / invalid TLS / timeout URL (`--in examples/simple.json --to xml --exchange https://127.0.0.1:59999/fail`) → exit `3`.
   - Live external HTTPS exchange (`--in examples/simple.json --to xml --exchange https://httpbin.org/post`) → exit `0`, `HTTP 200 OK (... ms) from https://httpbin.org/post` on `stderr`, XML on `stdout`.
3. **Go Backend Verification:**
   ```bash
   cd backend && go vet ./... && go build -o /dev/null .
   ```
   Verify `POST /mock/receive` returns `404` (or falls through to static handler without mock route) and `POST /api/run` works across `convert`, `validate`, and `exchange`.
4. **Docker Image Verification:**
   ```bash
   docker build --pull=false -t databridge .
   docker compose config --quiet
   docker run --rm databridge ./demo.sh
   ```
   Plus live container verification of `GET /`, `GET /api/health`, and `POST /api/run` (convert + validate + external HTTPS exchange).

### Manual Verification
- Start the server (`docker compose up --build` or `cd backend && go run .`) and open `http://localhost:8080`.
- Switch through `Convert`, `Validate`, and `Exchange` modes, verify the `Exchange Endpoint` input defaults to `https://httpbin.org/post`, test all 3 sample fixtures (*Simple*, *Nested/Repeated*, *Broken Syntax*), and inspect the echoed command, `stderr`, and external HTTP response receipt in the inspector panel.
