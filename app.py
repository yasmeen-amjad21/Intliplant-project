import os
import time
import threading
import json
import re
from collections import deque

import serial
from flask import Flask, render_template, Response, jsonify

SERIAL_PORT = os.environ.get("SERIAL_PORT", "COM12")
BAUD = 9600

app = Flask(__name__)

clients = []
clients_lock = threading.Lock()

latest = {"ts": 0, "raw": "", "data": {}}
latest_lock = threading.Lock()

pair_re = re.compile(r"(\w+)=(-?\d+(\.\d+)?)")

def parse_kv(line: str) -> dict:
    d = {}
    for m in pair_re.finditer(line):
        k = m.group(1)
        v = m.group(2)
        d[k] = float(v) if "." in v else int(v)
    return d

def serial_reader():
    global latest
    while True:
        try:
            print(f"[serial] opening {SERIAL_PORT} @ {BAUD}")
            ser = serial.Serial(SERIAL_PORT, BAUD, timeout=1)
            time.sleep(2)

            while True:
                raw = ser.readline()
                if not raw:
                    continue

                line = raw.decode(errors="ignore").strip()
                if not line:
                    continue

                data = parse_kv(line)

                # 🔁 FIX: invert soil percentage (sensor reversed)
                if "soilPct" in data:
                    data["soilPct"] = max(0, min(100, 100 - int(data["soilPct"])))

                payload = {"ts": time.time(), "raw": line, "data": data}

                with latest_lock:
                    latest = payload

                with clients_lock:
                    for q in clients[:]:
                        try:
                            q.append(payload)
                        except Exception:
                            clients.remove(q)

        except Exception as e:
            print("[serial error]", e)
            time.sleep(2)

@app.get("/")
def index():
    return render_template("index.html")

@app.get("/api/latest")
def api_latest():
    with latest_lock:
        return jsonify(latest)

@app.get("/api/stream")
def stream():
    q = deque()
    with clients_lock:
        clients.append(q)

    def gen():
        try:
            yield ": connected\n\n"
            while True:
                if q:
                    item = q.popleft()
                    yield "event: msg\n"
                    yield "data: " + json.dumps(item) + "\n\n"
                else:
                    yield ": ping\n\n"
                    time.sleep(1)
        finally:
            with clients_lock:
                if q in clients:
                    clients.remove(q)

    return Response(gen(), mimetype="text/event-stream")

if __name__ == "__main__":
    threading.Thread(target=serial_reader, daemon=True).start()
    app.run(host="0.0.0.0", port=5000, debug=True, threaded=True, use_reloader=False)
