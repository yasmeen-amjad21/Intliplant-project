const statusEl = document.getElementById("status");
const dotEl = document.getElementById("dot");
const lastEl = document.getElementById("last");
const healthEl = document.getElementById("health");

const cardSoil = document.getElementById("cardSoil");
const cardPump = document.getElementById("cardPump");
const cardLight = document.getElementById("cardLight");
const cardTemp = document.getElementById("cardTemp");
const cardHum = document.getElementById("cardHum");

function setText(id, val) {
  const el = document.getElementById(id);
  if (el) el.textContent = val;
}

function setFill(id, pct) {
  const el = document.getElementById(id);
  if (!el) return;
  el.style.width = Math.max(0, Math.min(100, pct)) + "%";
}

function fmtTime(ts) {
  return new Date(ts * 1000).toLocaleTimeString();
}

function setConnected(ok) {
  statusEl.textContent = ok ? "Status: connected" : "Status: disconnected";
  dotEl.style.background = ok ? "#22c55e" : "#ef4444";
}

// ===== Sparklines =====
function drawSpark(id, arr) {
  const c = document.getElementById(id);
  if (!c || arr.length < 2) return;
  const ctx = c.getContext("2d");
  const w = c.width, h = c.height;
  ctx.clearRect(0, 0, w, h);

  const min = Math.min(...arr);
  const max = Math.max(...arr);
  const span = max - min || 1;

  ctx.strokeStyle = "#375534";
  ctx.beginPath();
  arr.forEach((v, i) => {
    const x = (i / (arr.length - 1)) * w;
    const y = h - ((v - min) / span) * h;
    i ? ctx.lineTo(x, y) : ctx.moveTo(x, y);
  });
  ctx.lineWidth = 2;
  ctx.stroke();
}

const tHist = [], soilHist = [];

const es = new EventSource("/api/stream");

es.onopen = () => setConnected(true);
es.onerror = () => setConnected(false);

es.addEventListener("msg", ev => {
  const p = JSON.parse(ev.data);
  const d = p.data || {};

  lastEl.textContent = "Last update: " + fmtTime(p.ts);
  healthEl.textContent = "Receiving data ✔";

  if ("t" in d) {
    setText("t", d.t.toFixed(1));
    tHist.push(d.t);
    if (tHist.length > 60) tHist.shift();
    drawSpark("sparkT", tHist);
  }

  if ("h" in d) setText("h", d.h.toFixed(1));

  if ("soilPct" in d) {
    setText("soilPct", d.soilPct);
    setFill("soilFill", d.soilPct);
    soilHist.push(d.soilPct);
    if (soilHist.length > 60) soilHist.shift();
    drawSpark("sparkSoil", soilHist);
  }

  if ("soilRaw" in d) setText("soilRaw", d.soilRaw);

  if ("pump" in d) {
    const on = d.pump === 1;
    setText("pump", on ? "ON" : "OFF");
    setText("pumpBadge", on ? "Watering" : "Idle");
  }

  if ("ldrL" in d) setText("ldrL", d.ldrL);
  if ("ldrR" in d) setText("ldrR", d.ldrR);
  if ("dark" in d) setText("dark", d.dark ? "YES" : "NO");
  if ("led" in d) setText("led", d.led ? "ON" : "OFF");

  if ("servo" in d) setText("servo", d.servo);
});
