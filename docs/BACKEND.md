# Go API Orchestration Backend (`backend/`)

The [backend/](../backend/) directory is a pure standard-library Go `net/http` service (`go 1.19`) that serves the static [frontend/](../frontend/) client and orchestrates [engine/build/databridge](../engine/build/databridge). It performs **no JSON/XML conversion** and contains **no local mock HTTP receiver**.

---

## 1. File Structure & Entry Point

- **[backend/go.mod](../backend/go.mod):** Zero external Go dependencies (`module databridge-backend`).
- **[backend/main.go](../backend/main.go) (`func main()`):**
  - Reads CLI flags and environment variables:
    - `-addr` / `PORT` (default `:8080`)
    - `-bin` / `DATABRIDGE_BIN` (auto-resolves `engine/build/databridge`, `../engine/build/databridge`, `build/databridge`, `../build/databridge`)
    - `-frontend` / `FRONTEND_DIR` (auto-resolves `frontend`, `../frontend`)
  - Wraps the `http.ServeMux` with `withCORS()` (`Access-Control-Allow-Origin: *`, `GET, POST, OPTIONS`, `Content-Type`) so the client works even if opened from a separate local dev port.
  - Registers `/api/health`, `/api/run`, and `/` (`http.FileServer(http.Dir(frontendDir))`).
- **[backend/internal/bridge/runner.go](../backend/internal/bridge/runner.go):** Implements `Runner.HandleRun()`, URL validation, temporary file lifecycle, subprocess execution, and stream parsing.

---

## 2. HTTP Endpoints

### `GET /api/health`
Returns server status and resolved paths:
```json
{
  "status": "ok",
  "binary": "../engine/build/databridge",
  "frontend": "../frontend"
}
```

### `POST /api/run`
Accepts up to 4 MB JSON request:
```json
{
  "input": "{\"hello\":\"world\"}",
  "mode": "convert",
  "target": "xml",
  "exchangeUrl": "https://httpbin.org/post"
}
```

**Execution Lifecycle in `Runner.HandleRun()`:**
1. Validates `mode` (`convert` | `validate` | `exchange`; defaults to `convert`).
2. In `exchange` mode, `validateExchangeURL()` requires `http://` or `https://` with a non-empty host (defaults to `https://httpbin.org/post` if blank; returns HTTP `400` if invalid).
3. Writes `input` to a temporary file via `os.CreateTemp("", "db-*.txt")` and schedules `defer os.Remove(tmpPath)`.
4. Builds CLI flags (`--in <tmpPath>`, plus `--validate`, `--to <json|xml>`, and `--exchange <url>`). When `target` is `"auto"`, `detectTargetFromInput()` flips `<...` → `json` and anything else → `xml`.
5. Executes the C binary under a **15-second `context.WithTimeout`**, capturing `stdout`, `stderr`, `exitCode` (via `errors.As(err, &exitErr)`), and `durationMs`.
6. Splits `[EXCHANGE_BODY_START]`...`[EXCHANGE_BODY_END]` out of `stderr` into `exchangeLog`, leaving clean status/timing and `[WARN]`/`[ERROR]` lines in `stderr`.

**Response Schema:**
```json
{
  "ok": true,
  "exitCode": 0,
  "durationMs": 793,
  "command": "./engine/build/databridge --in /tmp/db-123.txt --to xml --exchange https://httpbin.org/post",
  "output": "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n...",
  "stderr": "HTTP 200 OK (769 ms) from https://httpbin.org/post",
  "exchangeLog": "{ \"args\": {}, ... }"
}
```
