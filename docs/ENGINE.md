# C11 Core Engine (`engine/`)

The [engine/](../engine/) directory is a standalone **C11 / CMake / CTest** project containing all file handling, format detection, parsing, Intermediate Representation (IR) mapping, serialization, and external HTTPS exchange logic.

---

## 1. Build Targets ([engine/CMakeLists.txt](../engine/CMakeLists.txt))

- **`databridge_core` (static library):** Compiles `filehandler.c`, `validator.c`, `json_parser.c`, `xml_parser.c`, and `converter.c`, linked with `PkgConfig::JANSSON`, `PkgConfig::LIBXML2`, and `m` (`-Wall -Wextra -pedantic`).
- **`databridge` (CLI executable):** Compiles `main.c` and `exchange.c`, linked with `databridge_core` and `PkgConfig::LIBCURL`.
- **CTest executables:** `test_json`, `test_xml`, and `test_converter` (each linked against `databridge_core`).

```bash
cd engine
cmake -S . -B build && cmake --build build
ctest --test-dir build --output-on-failure
```

---

## 2. Internal Data Pipeline

```mermaid
flowchart LR
    A["read_file()"] --> B["detect_format()"]
    B -->|"--validate"| C["validate_data()"]
    B -->|"FORMAT_JSON"| D["parse_json_to_ir()"]
    B -->|"FORMAT_XML"| E["parse_xml_to_ir()"]
    D --> F["DataNode IR Tree"]
    E --> F
    F -->|"--to json"| G["ir_to_json()"]
    F -->|"--to xml"| H["ir_to_xml()"]
    G --> I["stdout + optional exchange_post()"]
    H --> I
```

---

## 3. Module Breakdown & Ownership Contracts

| Module | Header / Source | Key Functions | Memory Ownership |
| :--- | :--- | :--- | :--- |
| **File Handler** | [filehandler.h](../engine/include/filehandler.h), [filehandler.c](../engine/src/filehandler.c) | `read_file()`, `write_file()` | `read_file()` returns heap `char *` (`file_size + 1` bytes, null-terminated); caller must `free()`. Handles `file_size == 0` and checks `ferror()`. |
| **Validator** | [validator.h](../engine/include/validator.h), [validator.c](../engine/src/validator.c) | `detect_format()`, `validate_data()` | No heap leak; `json_loads(..., JSON_REJECT_DUPLICATES)` freed via `json_decref()`, `xmlReadMemory(..., XML_PARSE_NONET)` freed via `xmlFreeDoc()`. |
| **JSON Parser** | [json_parser.h](../engine/include/json_parser.h), [json_parser.c](../engine/src/json_parser.c) | `parse_json_to_ir()`, `inspect_json()` | Returns heap `DataNode *` tree; caller must call `node_free()`. Internal `json_t *` is freed via `json_decref()` on all paths. |
| **XML Parser** | [xml_parser.h](../engine/include/xml_parser.h), [xml_parser.c](../engine/src/xml_parser.c) | `parse_xml_to_ir()`, `inspect_xml()` | Returns heap `DataNode *` tree; caller must call `node_free()`. Attributes freed with `xmlFree()`, doc freed with `xmlFreeDoc()`. |
| **Converter (IR)** | [converter.h](../engine/include/converter.h), [converter.c](../engine/src/converter.c) | `node_create()`, `node_add_child()`, `node_free()`, `ir_to_json()`, `ir_to_xml()` | `ir_to_json()` and `ir_to_xml()` return standard `malloc` heap `char *` (copying out of `xmlDocDumpFormatMemoryEnc` + `xmlFree`); caller uses `free()`. |
| **HTTP Exchange** | [exchange.h](../engine/include/exchange.h), [exchange.c](../engine/src/exchange.c) | `exchange_init()`, `exchange_post()`, `exchange_result_free()`, `exchange_cleanup()` | Caller must call `exchange_result_free(&res)` to free `res.response_body`. Enforces `curl_slist_free_all` + `curl_easy_cleanup` once. |
| **CLI Entry** | [main.c](../engine/src/main.c) | `main(int argc, char *argv[])` | Frees `input`, `ir`, `output`, and `ExchangeResult` on every exit path (`0–3`). |

---

## 4. Intermediate Representation (`DataNode`) & Mapping Rules

Defined in [converter.h](../engine/include/converter.h):
- `NodeType`: `NODE_OBJECT`, `NODE_ARRAY`, `NODE_STRING`, `NODE_NUMBER`, `NODE_BOOL`, `NODE_NULL`.
- `DataNode` stores `key`, `str_val`, `num_val` + `int_val` + `is_int`, `bool_val`, `is_attr`, and dynamic `children` (`child_count`).

**JSON ↔ XML Reconciliation Rules:**
1. **XML Attributes → `@name`:** Attributes on `<item id="1">` become child `NODE_STRING` nodes with `key = "@id"` and `is_attr = true`. Converting back to XML emits them as XML attributes on the parent tag.
2. **Repeated Sibling Tags → `NODE_ARRAY`:** When an XML parent has multiple direct children with the same tag name (e.g., `<role>admin</role><role>editor</role>`), `xml_parser.c` groups them into a `NODE_ARRAY` so JSON objects never lose repeated elements.
3. **Mixed Content → `#text`:** Elements containing both text and child tags preserve non-whitespace text under `"#text"` and emit a `[WARN]` summary on `stderr`.
4. **Empty Self-Closing Tags → `NODE_NULL`:** `<middleName />` (no attributes, no child elements, no text) maps to `NODE_NULL`.
5. **Exact Numbers:** `parse_json_to_ir()` preserves `is_int` (`long long` vs `double`) so integers don't gain trailing decimals during serialization.
6. **XML Key Sanitization:** Leading digits or invalid characters in JSON keys (e.g., `"123bad"`) are sanitized (`_123bad`) in `ir_to_xml()` with a `[WARN]` on `stderr`.

---

## 5. CLI Contract & `libcurl` External HTTPS

```text
./engine/build/databridge --in <path> [--to <json|xml>] [--validate] [--exchange [url]]
```

| Exit Code | Meaning |
| :---: | :--- |
| `0` | Success (`stdout` contains converted payload only; empty on `--validate`) |
| `1` | File / I/O error (missing file, unreadable path, missing `--in`, bad CLI flag) |
| `2` | Parse / validation error (malformed JSON/XML, duplicate JSON keys, unknown format, invalid `--to`) |
| `3` | Conversion / HTTP exchange error (`libcurl` DNS/TLS/timeout failure or non-2xx HTTP status) |

**`libcurl` Safety Settings ([exchange.c](../engine/src/exchange.c)):**
- `CURLOPT_CONNECTTIMEOUT` = `5L`, `CURLOPT_TIMEOUT` = `10L`
- `CURLOPT_SSL_VERIFYPEER` = `1L`, `CURLOPT_SSL_VERIFYHOST` = `2L`
- Captures `CURLINFO_RESPONSE_CODE`, `CURLINFO_TOTAL_TIME` (`elapsed_ms`), and response body via `write_callback`.
- Emits `HTTP <status> OK (<ms> ms) from <url>` and `[EXCHANGE_BODY_START]`...`[EXCHANGE_BODY_END]` on `stderr` (keeping `stdout` pure).
