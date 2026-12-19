"""Run python mock_server.py --scenario alarm or select /api/status?scenario=delay."""
import argparse
import json
import random
import time
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlparse

WEB_DIR = Path(__file__).resolve().parent / "web"
SCENARIOS = ("random", "normal", "alarm", "sensor", "delay", "offline", "http", "invalid")


class MockESP32Handler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(WEB_DIR), **kwargs)

    def do_GET(self):
        url = urlparse(self.path)
        if url.path == "/api/health":
            return self.reply(200, {"status": "ok"})
        if url.path != "/api/status":
            return super().do_GET()

        mode = parse_qs(url.query).get("scenario", [self.server.scenario])[0]
        if mode not in SCENARIOS:
            return self.reply(400, {"error": "Unknown scenario"})
        if mode == "offline":
            # Drop the connection before sending HTTP headers.
            self.close_connection = True
            return
        if mode == "sensor":
            return self.reply(503, {"error": "Sensor data unavailable"})
        if mode == "http":
            return self.reply(500, {"error": "Internal server error"})
        if mode == "invalid":
            return self.reply(200, {"temperature": None})
        if mode == "delay":
            time.sleep(8)

        temperature = round(random.uniform(31, 35) if mode == "alarm"
                            else random.uniform(22, 35 if mode == "random" else 27), 1)
        humidity = round(random.uniform(30 if mode == "random" else 45, 70), 1)
        self.reply(200, {
            "temperature": temperature,
            "humidity": humidity,
            "alarmActive": temperature > 30 or humidity < 40,
            "wifiConnected": True,
            "sampleAgeMs": 0
        })

    def reply(self, status, data):
        body = json.dumps(data).encode()
        try:
            self.send_response(status)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(body)
        except (BrokenPipeError, ConnectionResetError):
            pass  # Expected when the dashboard times out.


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--scenario", choices=SCENARIOS, default="random")
    parser.add_argument("--port", type=int, default=8000)
    args = parser.parse_args()
    with ThreadingHTTPServer(("127.0.0.1", args.port), MockESP32Handler) as server:
        server.scenario = args.scenario
        print(f"Mock ESP32 server: http://127.0.0.1:{server.server_port} ({args.scenario})", flush=True)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass
