const connection = document.getElementById("connection");
const controlsHint = document.getElementById("control-hint");
const light1 = document.getElementById("light1");
const light2 = document.getElementById("light2");
const fan = document.getElementById("fan");
const fanValue = document.getElementById("fan-value");
const neo = document.getElementById("neo");

function showNumber(id, value, digits = 1) {
  document.getElementById(id).textContent = value == null ? "--" : Number(value).toFixed(digits);
}

async function refreshStatus() {
  try {
    const response = await fetch("/api/status", { cache: "no-store" });
    if (!response.ok) throw new Error("HTTP " + response.status);
    const data = await response.json();
    showNumber("temperature", data.temperature);
    showNumber("humidity", data.humidity);
    showNumber("gas", data.gas, 0);
    showNumber("tinyml", data.tinyml, 3);

    const registered = data.registered || {};
    light1.disabled = !registered.light1;
    light2.disabled = !registered.light2;
    fan.disabled = !registered.fan;
    neo.disabled = !registered.neo;
    if (registered.light1) light1.checked = Boolean(data.light1);
    if (registered.light2) light2.checked = Boolean(data.light2);
    if (registered.fan) {
      fan.value = Number(data.fan || 0);
      fanValue.value = fan.value;
      fanValue.textContent = fan.value;
    }
    if (registered.neo && /^#[0-9a-fA-F]{6}$/.test(data.neo || "")) neo.value = data.neo;

    const controlsReady = registered.light1 || registered.light2 || registered.fan || registered.neo;
    controlsHint.textContent = controlsReady ? "Control ready." : "Waiting for EDGE2 registration.";
    connection.textContent = data.ip ? "Collector running at " + data.ip : "Web server is running.";
    connection.className = "online";
  } catch (error) {
    connection.textContent = "Fail to connect to collector: " + error.message;
    connection.className = "offline";
  }
}

async function sendControl(payload) {
  try {
    const response = await fetch("/api/control", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(payload)
    });
    const result = await response.json();
    if (!response.ok) throw new Error(result.error || ("HTTP " + response.status));
    await refreshStatus();
  } catch (error) {
    connection.textContent = "Command not accepted: " + error.message;
    connection.className = "offline";
  }
}

light1.addEventListener("change", () => sendControl({ light1: light1.checked }));
light2.addEventListener("change", () => sendControl({ light2: light2.checked }));
fan.addEventListener("input", () => { fanValue.value = fan.value; fanValue.textContent = fan.value; });
fan.addEventListener("change", () => sendControl({ fan: Number(fan.value) }));
neo.addEventListener("change", () => sendControl({ neo: neo.value.toUpperCase() }));
document.getElementById("refresh").addEventListener("click", refreshStatus);

refreshStatus();
setInterval(refreshStatus, 1500);
