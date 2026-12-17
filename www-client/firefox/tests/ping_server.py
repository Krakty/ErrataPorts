# fx4: one-shot HTTP server that logs a pingsender POST.
import http.server
import sys


class Handler(http.server.BaseHTTPRequestHandler):
    def do_POST(self):
        n = int(self.headers.get("Content-Length", 0))
        body = self.rfile.read(n)
        print("POST", self.path, len(body), self.headers.get("Content-Encoding"),
              self.headers.get("User-Agent"), flush=True)
        self.send_response(200)
        self.end_headers()


port = int(sys.argv[1]) if len(sys.argv) > 1 else 8765
http.server.HTTPServer(("127.0.0.1", port), Handler).handle_request()
