# DataBridge — Defense Script & Lecturer Q&A Guide

Use this sheet to run a clean 5-minute cold-start demonstration and answer architectural questions concisely.

---

## 1. 5-Minute Cold-Start Demo Script

### Part A — Terminal Proof (C Engine & CTest, ~1.5 min)
From [DataBridge/](../):
```bash
cd engine && cmake --build build && ctest --test-dir build --output-on-failure && cd ..
./demo.sh
```
Point out:
- `ctest` passes `test_json`, `test_xml`, and `test_converter` (`3/3`).
- `stdout` emits only clean JSON/XML; `stderr` emits `[INFO]`, `[WARN]` IR mapping logs, and `[ERROR]` diagnostics.
- Broken syntax exits `2`; unreachable exchange URL exits `3`.

### Part B — Three-Tier Web Demo (~3.5 min)
Start the backend (or `docker run --rm -p 8080:8080 databridge`) and open `http://localhost:8080`:
```bash
cd backend && go run .
```
1. **Convert (JSON → XML):** Keep `Simple (JSON)` loaded, click **Run** → show formatted XML and exact CLI command `./engine/build/databridge --in ... --to xml`.
2. **Convert (XML → JSON):** Select `Nested / Repeated (XML)`, click **Run** → open **stderr / Exchange Receipt** to show `@attr`, `NODE_ARRAY`, and `#text` IR warnings.
3. **Validate (Error Path):** Switch mode pill to **Validate**, load `Broken Syntax (JSON)`, click **Run** → show `ERROR (exit 2)` and line/column parse error.
4. **Exchange (External HTTPS via `libcurl`):** Load `Simple (JSON)`, switch mode pill to **Exchange** (`https://httpbin.org/post`), click **Run** → show `HTTP 200 OK (... ms)` and the echoed receipt from `httpbin.org`.

---

## 2. Lecturer Q&A Cheat-Sheet

### Q1: Why use C with Jansson/Libxml2/libcurl instead of writing conversion in Go or JavaScript?
- **Answer:** The course focus is low-level systems integration in C11. Jansson and Libxml2 handle RFC-compliant escaping, CDATA, and syntax validation safely, `libcurl` handles real HTTPS transport with TLS verification and timeouts, and Go serves strictly as a thin orchestration backend that executes the compiled C binary (`./engine/build/databridge`).

### Q2: Why build an Intermediate Representation (`DataNode`) instead of converting JSON straight to XML?
- **Answer:** Direct conversion couples `Jansson` and `Libxml2` (`N × M` converters). With [DataNode](../engine/include/converter.h), parsers only produce IR nodes and serializers only consume IR nodes (`N + M`). It also centralizes structural mismatches: XML attributes (`@name`), repeated sibling tags (`NODE_ARRAY`), mixed content (`#text`), empty tags (`NODE_NULL`), and integer vs. float precision (`is_int`).

### Q3: How do you prevent memory leaks and dangling pointers in C?
- **Answer:** Every dynamic function has a documented **single-ownership contract**: `read_file()` allocates `file_size + 1` bytes and transfers `free()` ownership to the caller; `parse_*_to_ir()` frees Jansson (`json_decref`) and Libxml2 (`xmlFreeDoc`) trees internally and transfers `DataNode *` ownership to `main()`, which calls `node_free()`; `exchange_result_free()` releases the `libcurl` response buffer. Every error path cleans up open resources once and returns immediately.

### Q4: Why separate `stdout` and `stderr` and use exit codes `0–3`?
- **Answer:** Pure `stdout` makes the C binary composable in shell pipes and unambiguous for the Go backend to capture. Routing diagnostics and IR warnings to `stderr` with distinct exit codes (`0` OK, `1` I/O, `2` parse/validation, `3` conversion/`libcurl` failure) lets callers distinguish bad user input from file errors or network timeouts.

### Q5: Why does the Go backend execute `databridge` as a subprocess with a 15-second timeout?
- **Answer:** A 15-second `context.WithTimeout` in [runner.go](../backend/internal/bridge/runner.go) protects the HTTP server from hanging if `libcurl` (5s connect / 10s total timeout) encounters slow external networks, and `defer os.Remove(tmpPath)` guarantees temporary files are cleaned up on every request.

### Q6: Why modular vanilla ES modules instead of React?
- **Answer:** Zero external CDNs, zero `npm`/`node_modules` toolchain, instant offline loading from Go's static file server, and clean separation of concerns across [index.html](../frontend/index.html), [styles.css](../frontend/css/styles.css), [samples.js](../frontend/js/samples.js), [api.js](../frontend/js/api.js), and [app.js](../frontend/js/app.js).
