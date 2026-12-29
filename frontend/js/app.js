import { runBridge } from "./api.js";
import { SAMPLES } from "./samples.js";

const MODE_TITLES = {
  convert: "Converted Output (stdout)",
  validate: "Validation Result",
  exchange: "Converted Payload Sent (stdout)",
};

let currentMode = "convert";

const pills = document.querySelectorAll(".pill");
const targetSelect = document.getElementById("targetSelect");
const exchangeUrlInput = document.getElementById("exchangeUrlInput");
const sampleSelect = document.getElementById("sampleSelect");
const runBtn = document.getElementById("runBtn");
const inputArea = document.getElementById("inputArea");
const inputPane = document.getElementById("inputPane");
const outputPre = document.getElementById("outputPre");
const outputTitle = document.getElementById("outputTitle");
const statusBadge = document.getElementById("statusBadge");
const timingMeta = document.getElementById("timingMeta");
const cmdEcho = document.getElementById("cmdEcho");
const toggleLogBtn = document.getElementById("toggleLogBtn");
const logPanel = document.getElementById("logPanel");
const logPre = document.getElementById("logPre");
const copyBtn = document.getElementById("copyBtn");
const downloadBtn = document.getElementById("downloadBtn");
const clearBtn = document.getElementById("clearBtn");
const loadFileBtn = document.getElementById("loadFileBtn");
const filePicker = document.getElementById("filePicker");

function setMode(mode) {
  currentMode = mode;
  pills.forEach((pill) => {
    pill.classList.toggle("active", pill.dataset.mode === mode);
  });
  targetSelect.disabled = mode === "validate";
  exchangeUrlInput.disabled = mode !== "exchange";
  outputTitle.textContent = MODE_TITLES[mode] || MODE_TITLES.convert;
}

function formatExchangeLog(rawLog) {
  if (!rawLog) return "";
  try {
    const parsed = JSON.parse(rawLog);
    return "External HTTP Response:\n" + JSON.stringify(parsed, null, 2);
  } catch {
    return "External HTTP Response:\n" + rawLog;
  }
}

function renderResult(data) {
  statusBadge.textContent = data.ok
    ? `OK (exit ${data.exitCode})`
    : `ERROR (exit ${data.exitCode})`;
  statusBadge.className = "badge " + (data.ok ? "ok" : "err");
  timingMeta.textContent = `${data.durationMs} ms`;
  cmdEcho.textContent = data.command || "./engine/build/databridge";
  cmdEcho.title = data.command || "";

  if (currentMode === "validate" && data.ok) {
    outputPre.className = "";
    outputPre.textContent = data.stderr || "Validation passed.";
  } else if (data.output && data.output.trim().length > 0) {
    outputPre.className = "";
    outputPre.textContent = data.output;
  } else {
    outputPre.className = "placeholder";
    outputPre.textContent = data.ok
      ? "(No stdout emitted)"
      : "(Execution failed — inspect stderr log below)";
  }

  const logs = [];
  if (data.stderr) {
    logs.push(data.stderr);
  }
  if (data.exchangeLog) {
    logs.push(formatExchangeLog(data.exchangeLog));
  }

  const combinedLog = logs.join("\n\n").trim();
  const lineCount = combinedLog ? combinedLog.split("\n").length : 0;
  toggleLogBtn.textContent = `stderr / Exchange Receipt (${lineCount})`;
  logPre.textContent = combinedLog || "No stderr output.";
  logPre.className = data.ok ? "info-log" : "";

  if (!data.ok || (currentMode === "exchange" && combinedLog)) {
    logPanel.classList.add("open");
  }
}

async function handleRun() {
  runBtn.disabled = true;
  runBtn.textContent = "Running...";

  try {
    const data = await runBridge({
      input: inputArea.value,
      mode: currentMode,
      target: targetSelect.value,
      exchangeUrl: exchangeUrlInput.value.trim(),
    });
    renderResult(data);
  } catch (err) {
    statusBadge.textContent = "ERROR";
    statusBadge.className = "badge err";
    logPre.textContent = "Bridge request failed: " + err.message;
    logPre.className = "";
    logPanel.classList.add("open");
  } finally {
    runBtn.disabled = false;
    runBtn.textContent = "Run (Ctrl+Enter)";
  }
}

function wireEvents() {
  pills.forEach((pill) => {
    pill.addEventListener("click", () => setMode(pill.dataset.mode));
  });

  sampleSelect.addEventListener("change", () => {
    const key = sampleSelect.value;
    if (key && SAMPLES[key]) {
      inputArea.value = SAMPLES[key];
    }
    sampleSelect.value = "";
  });

  clearBtn.addEventListener("click", () => {
    inputArea.value = "";
    inputArea.focus();
  });

  loadFileBtn.addEventListener("click", () => filePicker.click());
  filePicker.addEventListener("change", async (e) => {
    const file = e.target.files[0];
    if (!file) return;
    inputArea.value = await file.text();
    filePicker.value = "";
  });

  ["dragenter", "dragover"].forEach((evt) => {
    inputPane.addEventListener(evt, (e) => {
      e.preventDefault();
      inputPane.classList.add("dragover");
    });
  });

  ["dragleave", "drop"].forEach((evt) => {
    inputPane.addEventListener(evt, (e) => {
      e.preventDefault();
      inputPane.classList.remove("dragover");
    });
  });

  inputPane.addEventListener("drop", async (e) => {
    const file = e.dataTransfer.files[0];
    if (file) {
      inputArea.value = await file.text();
    }
  });

  toggleLogBtn.addEventListener("click", () => {
    logPanel.classList.toggle("open");
  });

  copyBtn.addEventListener("click", async () => {
    if (outputPre.classList.contains("placeholder")) return;
    try {
      await navigator.clipboard.writeText(outputPre.textContent);
      copyBtn.textContent = "Copied";
    } catch {
      copyBtn.textContent = "Failed";
    }
    setTimeout(() => {
      copyBtn.textContent = "Copy";
    }, 1200);
  });

  downloadBtn.addEventListener("click", () => {
    if (outputPre.classList.contains("placeholder")) return;
    const text = outputPre.textContent;
    const isXml = text.trimStart().startsWith("<");
    const blob = new Blob([text], {
      type: isXml ? "application/xml" : "application/json",
    });
    const url = URL.createObjectURL(blob);
    const link = document.createElement("a");
    link.href = url;
    link.download = isXml ? "databridge-output.xml" : "databridge-output.json";
    link.click();
    URL.revokeObjectURL(url);
  });

  runBtn.addEventListener("click", handleRun);
  inputArea.addEventListener("keydown", (e) => {
    if ((e.ctrlKey || e.metaKey) && e.key === "Enter") {
      e.preventDefault();
      handleRun();
    }
  });
}

// Preload Simple sample for immediate demo readiness
inputArea.value = SAMPLES.simple;
setMode("convert");
wireEvents();
