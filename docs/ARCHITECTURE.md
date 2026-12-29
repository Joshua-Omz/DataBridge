# DataBridge — System Architecture

**DataBridge** (IFT 403 — *Automated Data Conversion and Exchange System Using JSON and XML*) is a three-tier system that reads, validates, converts, and exchanges payloads between **JSON** and **XML**.

---

## 1. Strict Architectural Boundaries

1. **Core Engine is Pure C11 ([engine/](../engine/)):**
   All file I/O, format detection, parsing (`Jansson` / `Libxml2`), Intermediate Representation (`DataNode` IR), serialization, and external HTTPS transport (`libcurl`) live in C. Neither Go nor JavaScript parses, converts, or transmits payloads.
2. **Go is Strictly an API Orchestration Backend ([backend/](../backend/)):**
   The Go `net/http` server serves static frontend assets and executes the compiled `./engine/build/databridge` binary as a subprocess, returning structured JSON (`stdout`, `stderr`, `exitCode`, `durationMs`, `exchangeLog`) to the browser. There is **no local mock HTTP receiver**.
3. **Frontend is a Zero-CDN Offline Browser Client ([frontend/](../frontend/)):**
   Built with modular HTML, CSS, and native browser ES modules with zero `npm` build steps or external CDN links.

```mermaid
flowchart LR
    FE["Frontend Client (frontend/)"] -->|"POST /api/run (JSON)"| BE["Go Orchestration Backend (backend/)"]
    BE -->|"exec (15s timeout) ./engine/build/databridge"| CE["C11 Core Engine (engine/)"]
    CE -->|"libcurl HTTPS POST (TLS ON)"| EXT["External HTTPS Endpoint (httpbin.org/post)"]
```

---

## 2. System Entry Points

| Tier | Entry Point | How It Starts | Role |
| :--- | :--- | :--- | :--- |
| **Container Runtime** | [Dockerfile](../Dockerfile) (`CMD`) | `docker compose up --build` or `docker run -p 8080:8080 databridge` | Boots `/app/databridge-backend` with paths to `/app/engine/build/databridge` and `/app/frontend`. |
| **HTTP Server / Backend** | [backend/main.go](../backend/main.go) (`func main()`) | `cd backend && go run .` | Resolves binary & frontend paths, registers `/api/health`, `/api/run`, `/` static handler, and listens on `:8080`. |
| **Browser Client** | [frontend/index.html](../frontend/index.html) → [frontend/js/app.js](../frontend/js/app.js) | Open `http://localhost:8080/` | Loads ES module `js/app.js`, preloads the `Simple` sample, calls `setMode("convert")`, and binds UI events via `wireEvents()`. |
| **C11 Core Engine** | [engine/src/main.c](../engine/src/main.c) (`int main(int argc, char *argv[])`) | `./engine/build/databridge --in ...` or invoked by Go `Runner` | Parses CLI flags, runs the C data pipeline, writes converted payload to `stdout`, diagnostics to `stderr`, and exits `0–3`. |

---

## 3. End-to-End Request Trace (`Exchange` Mode)

```mermaid
sequenceDiagram
    actor User
    participant UI as "frontend/js/app.js + api.js"
    participant Go as "backend/internal/bridge/runner.go"
    participant C as "engine/src/main.c"
    participant Ext as "External HTTPS (httpbin.org/post)"

    User->>UI: "Select Exchange, paste JSON, click Run"
    UI->>Go: "POST /api/run {input, mode, target, exchangeUrl}"
    Go->>Go: "Validate URL & write os.CreateTemp file"
    Go->>C: "exec ./engine/build/databridge --in /tmp/db-*.txt --to xml --exchange https://httpbin.org/post"
    C->>C: "read_file -> detect_format -> parse_json_to_ir -> ir_to_xml"
    C->>Ext: "libcurl HTTPS POST (Content-Type: application/xml)"
    Ext-->>C: "HTTP 200 OK + JSON receipt body"
    C-->>Go: "stdout: XML payload | stderr: HTTP 200 OK (ms) + [EXCHANGE_BODY_START]...body...[EXCHANGE_BODY_END]"
    Go->>Go: "Remove temp file, split stderr vs exchangeLog"
    Go-->>UI: "200 OK {ok, exitCode, durationMs, command, output, stderr, exchangeLog}"
    UI-->>User: "Render XML in output pane & receipt in inspector"
```

---

## 4. Core "Why?" Design Decisions

- **Why C11 + `Jansson` / `Libxml2` / `libcurl`?** Eliminates fragile regex/string-splitting bugs on escaping, CDATA, and HTTP framing while demonstrating low-level systems engineering (`malloc`/`free` ownership, `FILE *` buffering, `stdout`/`stderr` separation).
- **Why an Intermediate Representation (`DataNode`)?** Decouples parsers from serializers (`N + M` instead of `N × M`) and centralizes JSON↔XML mismatch rules (`@attr`, repeated tags, `#text`, `null`, numeric types) in one place.
- **Why a Go Subprocess Bridge Instead of C HTTP Server or Rewriting in Go?** Keeps HTTP routing and 15s subprocess timeout management simple and safe via Go's standard library while proving 100% of conversion and `libcurl` transport runs inside C.
- **Why Vanilla ES Modules Instead of React?** Zero `node_modules`, zero bundler setup, works completely offline, and keeps the single-screen UI ~200 lines of clean JS.

---

## 5. Component Documentation Index

- **C11 Core Engine:** [ENGINE.md](ENGINE.md)
- **Go API Orchestration Backend:** [BACKEND.md](BACKEND.md)
- **Modular Offline Frontend:** [FRONTEND.md](FRONTEND.md)
- **Docker & Fallback Script:** [DOCKER.md](DOCKER.md)
- **Defense Script & Lecturer Q&A:** [DEFENSE_GUIDE.md](DEFENSE_GUIDE.md)
- **Specification Discrepancy Log:** [SPEC_DISCREPANCIES.md](SPEC_DISCREPANCIES.md)
