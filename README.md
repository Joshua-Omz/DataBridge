X# DataBridge

Automated Data Conversion and Exchange System between **JSON** and **XML** (IFT 403), structured into three independent tiers:

```text
DataBridge/
├── engine/            # Pure C11 core engine (CMake + CTest + Jansson + Libxml2 + libcurl)
├── backend/           # Modular Go net/http API orchestration backend (no mock receiver)
├── frontend/          # Modular browser client (HTML + CSS + ES modules, zero CDNs)
├── examples/          # Shared JSON/XML sample fixtures
├── docs/              # Full architecture, component, Docker, and defense documentation
├── demo.sh            # Direct CLI terminal fallback script
├── Dockerfile         # Multi-stage build (C engine + CTest + Go backend + frontend)
└── compose.yaml       # Single-command container startup on port 8080
```

---

## Documentation Suite

| Document | Contents |
| :--- | :--- |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | System overview, strict tier boundaries, all entry points, sequence diagrams, and design rationale |
| [docs/ENGINE.md](docs/ENGINE.md) | C11 pipeline, CMake/CTest targets, `DataNode` IR & mapping rules, CLI contract (`0–3`), `libcurl` HTTPS |
| [docs/BACKEND.md](docs/BACKEND.md) | Go `net/http` API orchestration (`GET /api/health`, `POST /api/run`), timeouts, and stream splitting |
| [docs/FRONTEND.md](docs/FRONTEND.md) | Modular ES-module client (`index.html`, `css/`, `js/`), modes, and CORS / API setup |
| [docs/DOCKER.md](docs/DOCKER.md) | 3-stage `Dockerfile`, `compose.yaml`, container CLI usage, and `demo.sh` fallback |
| [docs/DEFENSE_GUIDE.md](docs/DEFENSE_GUIDE.md) | 5-minute cold-start demo script and lecturer Q&A cheat-sheet |
| [docs/SPEC_DISCREPANCIES.md](docs/SPEC_DISCREPANCIES.md) | Discrepancy log comparing the former contingency design vs. the clarified specification |

---

## Quick Start

### Native
```bash
# 1. Build & test the C11 engine
cd engine && cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure

# 2. Start the Go API backend (serves frontend/ on http://localhost:8080)
cd ../backend && go run .
```
Or run `./demo.sh` from the repository root (`RUN_EXTERNAL_EXCHANGE=1 ./demo.sh` to include live `https://httpbin.org/post`).

### Docker
```bash
docker compose up --build
```
Or run directly:
```bash
docker build -t databridge .
docker run --rm -p 8080:8080 databridge
```
