# DataBridge C Engine (`engine/`)

Pure **C11** JSON ↔ XML conversion, validation, and external HTTPS exchange engine (`Jansson`, `Libxml2`, `libcurl`) built with **CMake/CTest**.

> **Note:** The Go API orchestration backend (`../backend/`) and modular web client (`../frontend/`) live outside this directory to keep the C engine decoupled. See [../docs/ENGINE.md](../docs/ENGINE.md) for the full technical reference and IR ownership contracts.

## Architecture & Pipeline

```text
Input File (--in)
  -> Format Detection (validator)
  -> Parser (Jansson / Libxml2)
  -> Intermediate Representation (DataNode IR tree)
  -> Serializer (JSON / XML)
  -> Output (stdout) & Optional External HTTPS POST Exchange (libcurl)
```

### IR Mapping Rules
- **XML Attributes:** Mapped to `@attrName` properties on the element's IR object (and serialized back as XML attributes on JSON -> XML).
- **Repeated Sibling Elements:** Multiple sibling tags with the same name (e.g., `<role>`, `<package>`) are grouped into a `NODE_ARRAY` so JSON objects never lose repeated values.
- **Mixed Content:** Elements combining child tags and text store non-whitespace text under `"#text"` and emit a warning on `stderr`.
- **Empty Elements & Types:** Empty self-closing XML elements (`<middleName />`) map to `NODE_NULL`; JSON integers and decimals preserve exact `long long` / `double` precision.
- **Key Sanitization:** JSON keys starting with digits or invalid XML characters are sanitized (e.g., `123bad` -> `_123bad`) with a `stderr` warning.

## Prerequisites (Ubuntu)

```bash
sudo apt update
sudo apt install -y build-essential cmake pkg-config libjansson-dev libxml2-dev libcurl4-openssl-dev
```

## Build & Run Unit Tests

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## CLI Contract

```text
./build/databridge --in <path> [--to <json|xml>] [--validate] [--exchange [url]]
```

- **Exit `0`**: Success
- **Exit `1`**: File / I/O or CLI argument error
- **Exit `2`**: Parse / validation error (malformed JSON or XML, unknown format)
- **Exit `3`**: Conversion / HTTP exchange error (`libcurl` failure, DNS/TLS/timeout error, or non-2xx HTTP status)
- **`stdout`**: Converted JSON or XML payload only
- **`stderr`**: Structured errors, validation summaries, IR mapping warnings, and HTTP status/timing metadata (`HTTP <code > OK (<ms> ms) from <url>`)

## Terminal Demo & Web UI

From the repository root (`../`):

```bash
./demo.sh
```

Or start the Go API orchestration backend and modular frontend client:

```bash
cd ../backend && go run .
```
