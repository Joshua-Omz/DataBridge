# Modular Offline Frontend (`frontend/`)

The [frontend/](../frontend/) directory is a zero-CDN, zero-bundler browser client built with HTML5, CSS3, and native ES modules.

---

## 1. Module Layout & Entry Point

| File | Responsibility |
| :--- | :--- |
| [frontend/index.html](../frontend/index.html) | Semantic split-pane layout, mode pills, target selector, `#exchangeUrlInput` (with `<datalist>` presets), sample dropdown, and bottom inspector strip. Loads `<script type="module" src="js/app.js">`. |
| [frontend/css/styles.css](../frontend/css/styles.css) | Dark high-contrast CSS variables, responsive two-column grid, drag-over border highlight, status pills, and collapsible log drawer. |
| [frontend/js/samples.js](../frontend/js/samples.js) | Exports `SAMPLES` (`simple`, `nested`, `broken`) matching the fixtures in [examples/](../examples/). |
| [frontend/js/api.js](../frontend/js/api.js) | Exports `runBridge({ input, mode, target, exchangeUrl })` (`POST /api/run`) and `fetchHealth()` (`GET /api/health`). |
| [frontend/js/app.js](../frontend/js/app.js) | **Browser entry point.** Initializes `SAMPLES.simple`, sets initial mode (`setMode("convert")`), wires DOM/keyboard events (`wireEvents()`), and renders `stdout`, `stderr`, and formatted `exchangeLog`. |

---

## 2. UI Modes & Controls

- **Mode Pills (`Convert` | `Validate` | `Exchange`):**
  - `Convert`: enables target selector (`Auto`, `xml`, `json`); disables `#exchangeUrlInput`.
  - `Validate`: disables both target selector and `#exchangeUrlInput`.
  - `Exchange`: enables both target selector and `#exchangeUrlInput` (default `https://httpbin.org/post`, preset `https://postman-echo.com/post`).
- **Input & Output Actions:**
  - Drag-and-drop or **Open File** (`.json`, `.xml`, `.txt`) into `#inputArea`.
  - **Run (`Ctrl+Enter` / `Cmd+Enter`)** executes `handleRun()`.
  - **Copy** and **Download** (`.xml` or `.json` auto-detected) on `#outputPre`.
- **Bottom Inspector Strip:**
  - Displays `OK (exit 0)` / `ERROR (exit N)`, execution time (`ms`), exact echoed CLI command (`./engine/build/databridge --in ...`), and a collapsible `stderr / Exchange Receipt` panel (auto-opens on errors or exchange responses).

---

## 3. API Connection & Local Serving Notes

- [frontend/js/api.js](../frontend/js/api.js) targets `http://localhost:8080` (`API_BASE`). Combined with CORS headers in [backend/main.go](../backend/main.go), the UI works both at `http://localhost:8080/` and when served from another local `http://` port (e.g., VS Code Live Server).
- **Do not open `index.html` via `file://`:** Browsers block `<script type="module">` imports over the `file://` protocol due to CORS rules. Always access it over `http://localhost:8080/`.
- **Why not React?** Node.js/`npm` are not required on the machine, and vanilla ES modules keep the single-screen UI dependency-free and fast to cold-start offline.
