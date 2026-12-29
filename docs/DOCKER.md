# Docker Packaging & Terminal Fallback (`Dockerfile`, `compose.yaml`, `demo.sh`)

DataBridge packages all three tiers (`engine/`, `backend/`, `frontend/`) plus shared fixtures ([examples/](../examples/)) and [demo.sh](../demo.sh) into a minimal, non-root Debian container.

---

## 1. Multi-Stage [Dockerfile](../Dockerfile)

| Stage | Base Image | Purpose |
| :--- | :--- | :--- |
| **`c-builder`** | `debian:bookworm-slim` | Installs `build-essential`, `cmake`, `pkg-config`, `libjansson-dev`, `libxml2-dev`, `libcurl4-openssl-dev`. Runs `cmake -S . -B build`, `cmake --build build`, and `ctest --test-dir build --output-on-failure` (fails the build if any C test fails). |
| **`go-builder`** | `debian:bookworm-slim` | Installs `golang-go` and builds a static binary (`CGO_ENABLED=0 GOOS=linux go build -trimpath -ldflags="-s -w"`) at `/out/databridge-backend`. |
| **`runtime`** | `debian:bookworm-slim` | Installs only runtime libraries (`ca-certificates`, `libjansson4`, `libxml2`, `libcurl4`), creates non-root user `databridge`, copies `/app/engine/build/databridge`, `/app/databridge-backend`, `/app/frontend/`, `/app/examples/`, and `/app/demo.sh`, and exposes `:8080`. |

> **Why `ca-certificates` is required in `runtime`:** `libcurl` verifies TLS certificates (`CURLOPT_SSL_VERIFYPEER = 1L`) when posting to external `https://` endpoints such as `https://httpbin.org/post`.

[.dockerignore](../.dockerignore) excludes `.git/`, `.vscode/`, `engine/build/`, `engine/.cache/`, `practice/`, `docs/`, and object files so host build artifacts never pollute the container build.

---

## 2. Common Commands

- **Build & run with Compose ([compose.yaml](../compose.yaml)):**
  ```bash
  docker compose up --build
  ```
- **Stop Compose service:**
  ```bash
  docker compose down
  ```
- **Build & run directly:**
  ```bash
  docker build -t databridge .
  docker run --rm -p 8080:8080 databridge
  ```
- **Run C CLI or fallback demo inside container:**
  ```bash
  docker run --rm databridge ./engine/build/databridge --in examples/simple.json --to xml
  docker run --rm databridge ./demo.sh
  ```

---

## 3. Terminal Fallback Script ([demo.sh](../demo.sh))

If a browser or port issue occurs during a live presentation, run `./demo.sh` from the repository root:
1. Validates `examples/simple.json` (`exit 0`).
2. Converts `examples/simple.json` → XML (`exit 0`).
3. Converts `examples/nested_repeated.xml` → JSON with `[WARN]` IR logs on `stderr` (`exit 0`).
4. Validates `examples/broken_syntax.json` (demonstrates structured `[ERROR]` + `exit 2`).
5. Tests an unreachable HTTPS URL (demonstrates `libcurl` error + `exit 3`).
6. Optional live external exchange: `RUN_EXTERNAL_EXCHANGE=1 ./demo.sh`.
