const API_BASE =
  window.location.port === "8080" ||
  window.location.protocol === "https:" ||
  (window.location.hostname !== "localhost" && window.location.hostname !== "127.0.0.1")
    ? ""
    : "http://localhost:8080";

export async function runBridge({ input, mode, target, exchangeUrl }) {
  const response = await fetch(`${API_BASE}/api/run`, {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ input, mode, target, exchangeUrl }),
  });

  if (!response.ok) {
    const text = await response.text();
    throw new Error(`HTTP ${response.status}: ${text || response.statusText}`);
  }

  return response.json();
}

export async function fetchHealth() {
  const response = await fetch(`${API_BASE}/api/health`);
  if (!response.ok) {
    throw new Error(`HTTP ${response.status}`);
  }
  return response.json();
}
