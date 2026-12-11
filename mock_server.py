import json
import random
from pathlib import Path
from http.server import ThreadingHTTPServer, SimpleHTTPRequestHandler
from urllib.parse import urlparse

PORT = 8000
WEB_DIR = Path(__file__).resolve().parent / "web"


class MockESP32Handler(SimpleHTTPRequestHandler):

    def __init__(self, *args, **kwargs):
        super().__init__(
            *args,
            directory=str(WEB_DIR),
            **kwargs
        )

    def do_GET(self):
        path = urlparse(self.path).path

        if path == "/api/status":
            temperature = round(random.uniform(22, 35), 1)
            humidity = round(random.uniform(30, 70), 1)

            alarm_active = (
                temperature > 30 or humidity < 40
            )

            data = {
                "temperature": temperature,
                "humidity": humidity,
                "alarmActive": alarm_active,
                "wifiConnected": True
            }

            response = json.dumps(data).encode("utf-8")

            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(response)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(response)

        else:
            super().do_GET()


server = ThreadingHTTPServer(
    ("127.0.0.1", PORT),
    MockESP32Handler
)

print(f"Mock ESP32 server: http://127.0.0.1:{PORT}")

try:
    server.serve_forever()
except KeyboardInterrupt:
    server.server_close()