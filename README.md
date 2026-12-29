# DataBridge

Automated Data Conversion and Exchange System between **JSON** and **XML** (IFT 403), structured into three independent tiers:

```text
DataBridge/
├── engine/            # Pure C11 core engine (CMake + CTest + Jansson + Libxml2 + libcurl)
├── backend/           # Modular Go net/http API orchestration backend (no mock receiver)
├── frontend/          # Modular browser client (HTML + CSS + ES modules, zero CDNs)
├── examples/          # Shared JSON/XML sample fixtures
├── docs/              # Architecture & specification discrepancy log
├── demo.sh            # Direct CLI terminal fallback script
├── Dockerfile         # Multi-stage build (C engine + CTest + Go backend + frontend)
└── compose.yaml       # Single-command container startup on port 8080
```

See [docs/SPEC_DISCREPANCIES.md](docs/SPEC_DISCREPANCIES.md) for the comparison between the earlier contingency design and the clarified three-tier external HTTPS specification.

## Run Locally (Native)

1. Build and test the C11 core engine:
   ```bash
   cd engine
   cmake -S . -B build && cmake --build build
   ctest --test-dir build --output-on-failure
   ```
2. Start the Go API orchestration backend (serves `frontend/` and drives `engine/build/databridge`):
   ```bash
   cd ../backend
   go run .
   ```
3. Open `http://localhost:8080` in your browser, or run `./demo.sh` from the repository root (`RUN_EXTERNAL_EXCHANGE=1 ./demo.sh` to include a live `https://httpbin.org/post` exchange).

## Run in Docker

```bash
docker compose up --build
```

Or build and run directly:

```bash
docker build -t databridge .
docker run --rm -p 8080:8080 databridge
```

CLI / terminal demo inside the container:

```bash
docker run --rm databridge ./engine/build/databridge --in examples/simple.json --to xml
docker run --rm databridge ./demo.sh
```
