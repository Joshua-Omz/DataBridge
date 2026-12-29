# Specification Discrepancy Log: Former Implementation vs. Clarified Architecture

This document records the discrepancies between the **former DataBridge implementation** (based on the initial *Demo Contingency Guide*) and the **newly clarified specification** (*DataBridge — Project Governance & Architecture Guide*, updated `2026-12-29`), along with how each item was consolidated.

---

## Summary of Architectural Shift

| Dimension | Former Implementation | Newly Clarified Specification |
| :--- | :--- | :--- |
| **Go Server Role** | Thin demo bridge **plus** an in-memory mock HTTP receiver (`POST /mock/receive`, `GET /mock/receipts`) | Strictly an **API orchestration backend** (`GET /`, `POST /api/run`, `GET /api/health`) with **no local mock HTTP receiver** |
| **HTTP Exchange Target** | Localhost mock endpoint (`http://127.0.0.1:8080/mock/receive`) for Wi-Fi-off demos | Real **external HTTPS endpoint** via `libcurl` (default: `https://httpbin.org/post`) |
| **Repository Layout** | `dataBridge_c/` containing `examples/`, `demo.sh`, `practice/`, stale root binary | `engine/` (pure C engine), root `examples/`, root `demo.sh`, `backend/`, `frontend/`, `docs/` |

---

## Detailed Discrepancies & Resolutions

### 1. Removal of Local Mock HTTP Receiver (`backend/internal/bridge/receiver.go`)
- **Former behavior:** `backend/internal/bridge/receiver.go` exposed `POST /mock/receive` and `GET /mock/receipts`, and `runner.go` hardcoded `--exchange http://127.0.0.1:<port>/mock/receive`.
- **Clarified spec (Sections 1 & 5):** Explicitly forbids a local mock HTTP receiver in Go; `libcurl` in C must target an external HTTPS endpoint.
- **Resolution:** Deleted `receiver.go` and removed `/mock/*` routes from [backend/main.go](file:///home/joshua101/Documents/400level%20folder/Projects/DataBridge/backend/main.go). `runner.go` now forwards user-supplied `exchangeUrl` (defaulting to `https://httpbin.org/post`).

### 2. `POST /api/run` Request Schema & Subprocess Timeout
- **Former behavior:** `RunRequest` accepted `{ input, mode, target }` and executed the C binary with a **5-second** `context.WithTimeout`.
- **Clarified spec (Section 5):** `RunRequest` accepts `{ input, mode, target, exchangeUrl }` and uses a **15-second** `context.WithTimeout` to accommodate external HTTPS round-trips.
- **Resolution:** Updated [backend/internal/bridge/runner.go](file:///home/joshua101/Documents/400level%20folder/Projects/DataBridge/backend/internal/bridge/runner.go) to validate `exchangeUrl` (`http://` / `https://`) and enforce a `15 * time.Second` timeout.

### 3. `libcurl` External HTTPS Safety, Timeouts & Timing Metadata
- **Former behavior:** `engine/src/exchange.c` used shorter timeouts (`CURLOPT_CONNECTTIMEOUT=3L`, `CURLOPT_TIMEOUT=5L`), did not capture elapsed request milliseconds, and relied on implicit TLS defaults without explicitly setting `CURLOPT_SSL_VERIFYPEER` / `CURLOPT_SSL_VERIFYHOST`.
- **Clarified spec (Sections 3 & 4):** Requires `CURLOPT_CONNECTTIMEOUT` (`5L`), `CURLOPT_TIMEOUT` (`10L`), TLS verification enabled (`1L`), HTTP code + response body capture, and structured timing metadata on `stderr`.
- **Resolution:** Updated [engine/include/exchange.h](file:///home/joshua101/Documents/400level%20folder/Projects/DataBridge/engine/include/exchange.h) (`elapsed_ms`), [engine/src/exchange.c](file:///home/joshua101/Documents/400level%20folder/Projects/DataBridge/engine/src/exchange.c) (`CURLINFO_TOTAL_TIME`, explicit TLS options, `5L`/`10L` timeouts), and [engine/src/main.c](file:///home/joshua101/Documents/400level%20folder/Projects/DataBridge/engine/src/main.c) (`HTTP <code > OK (<ms> ms) from <url>`).

### 4. `stderr` vs. `exchangeLog` Stream Separation
- **Former behavior:** `main.c` wrote `[EXCHANGE] POST ...` and `[EXCHANGE] Receipt: ...` together on `stderr`, and `runner.go` duplicated them into `exchangeLog`.
- **Clarified spec (Section 5):** `stderr` carries status/timing metadata (`HTTP 200 OK (412 ms) from https://httpbin.org/post`) and IR warnings, while `exchangeLog` carries the external server's response body cleanly.
- **Resolution:** `main.c` wraps the response body in `[EXCHANGE_BODY_START]` / `[EXCHANGE_BODY_END]` markers on `stderr`, and `runner.go` splits that body cleanly into `RunResponse.ExchangeLog` while keeping `RunResponse.Stderr` concise.

### 5. Frontend Exchange Endpoint Control
- **Former behavior:** [frontend/index.html](file:///home/joshua101/Documents/400level%20folder/Projects/DataBridge/frontend/index.html) had mode pills, target selector, and sample loader, but no URL input for `--exchange`.
- **Clarified spec (Section 6):** Top control bar must provide an **Exchange Endpoint** input defaulting to `https://httpbin.org/post` (with `https://postman-echo.com/post` option).
- **Resolution:** Added `#exchangeUrlInput` + `<datalist>` presets to `frontend/index.html`, styled in [frontend/css/styles.css](file:///home/joshua101/Documents/400level%20folder/Projects/DataBridge/frontend/css/styles.css), and wired through [frontend/js/api.js](file:///home/joshua101/Documents/400level%20folder/Projects/DataBridge/frontend/js/api.js) and [frontend/js/app.js](file:///home/joshua101/Documents/400level%20folder/Projects/DataBridge/frontend/js/app.js).

### 6. Repository Directory Layout & Legacy Cleanup
- **Former behavior:** C engine lived in `dataBridge_c/` (alongside `examples/`, `demo.sh`, `practice/`, unused `greeting.h/.c`, and stale `databridge`/`data.txt` artifacts).
- **Clarified spec (Section 2):** Places pure C code under `engine/`, shared fixtures at root `examples/`, and `demo.sh` at repository root.
- **Resolution:** Renamed `dataBridge_c/` → `engine/`, moved `examples/` and `demo.sh` to root, moved learning exercises out to `practice/`, removed stale artifacts and `greeting.*`, and updated `.vscode/settings.json`, `Dockerfile`, `compose.yaml`, and `README.md`.

### 7. Deliberate Structural Deviations Retained by User Preference
1. **Modular Multi-File Frontend (`frontend/`):** The guide sketches a single `frontend/index.html`; per user direction, the frontend remains modular (`index.html`, `css/styles.css`, `js/app.js`, `js/api.js`, `js/samples.js`) while still having zero external CDN dependencies.
2. **Modular Go Backend (`backend/internal/bridge/runner.go`):** The guide sketches a single `backend/main.go`; per user direction, HTTP orchestration lives in `backend/internal/bridge/runner.go` alongside `backend/main.go`.
3. **File Handler Naming (`filehandler.h/.c`):** Retained existing `filehandler.h` / `filehandler.c` naming from the earlier C tutoring milestones rather than renaming to `file_handler.h/.c`.
4. **CLI `--exchange` Default:** `engine/src/main.c` preserves explicit `--exchange <url>` while also falling back to `https://httpbin.org/post` if `--exchange` is passed without a URL argument.
