# -*- coding: utf-8 -*-
# سيرفر محلي بسيط يربط history.dll بصفحة HTML (مكتبة بايثون القياسية فقط)
import ctypes, json, os, threading, urllib.request
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse, parse_qs

HOST = "0.0.0.0" if os.environ.get("PORT") else "127.0.0.1"
PORT = int(os.environ.get("PORT", 8000))
BASE = os.path.dirname(os.path.abspath(__file__))

# فولدر الواجهة: web جنب src (DS_Project\web) أو جوه src
WEB = next((os.path.normpath(p) for p in (os.path.join(BASE, "..", "web"), os.path.join(BASE, "web"), BASE) if os.path.isfile(os.path.join(p, "index.html"))), BASE)

# تحميل الـ DLL من نفس فولدر السكريبت (على لينكس للتجربة: history.so)
name = "history.dll" if os.name == "nt" else "history.so"
lib = ctypes.CDLL(os.path.join(BASE, name))

# ===== تحديد أنواع الدوال =====
TEXT = ctypes.c_char_p

lib.visitPage.argtypes = [TEXT]
lib.deleteHistory.argtypes = [TEXT]
lib.searchHistory.argtypes = [TEXT]
lib.addBookmark.argtypes = [TEXT]
lib.deleteBookmark.argtypes = [TEXT]
lib.searchBookmark.argtypes = [TEXT]
lib.goToHistory.argtypes = [ctypes.c_int]

lib.getHistoryURL.argtypes = [ctypes.c_int]
lib.getBackURL.argtypes = [ctypes.c_int]
lib.getForwardURL.argtypes = [ctypes.c_int]
lib.getBookmarkURL.argtypes = [ctypes.c_int]

lib.getCurrentURL.restype = TEXT
lib.getHistoryURL.restype = TEXT
lib.getBackURL.restype = TEXT
lib.getForwardURL.restype = TEXT
lib.getBookmarkURL.restype = TEXT

lib.getHistoryCount.restype = ctypes.c_int
lib.getBackCount.restype = ctypes.c_int
lib.getForwardCount.restype = ctypes.c_int
lib.getBookmarkCount.restype = ctypes.c_int
lib.goBack.restype = ctypes.c_int
lib.goForward.restype = ctypes.c_int
lib.deleteHistory.restype = ctypes.c_int
lib.searchHistory.restype = ctypes.c_int
lib.addBookmark.restype = ctypes.c_int
lib.deleteBookmark.restype = ctypes.c_int
lib.searchBookmark.restype = ctypes.c_int

# قفل بسيط: طلب واحد بس في نفس الوقت (الملفات كلها في الذاكرة)
LOCK = threading.Lock()

lib.initHistory()
lib.initBookmarks()

def dec(b):
    return b.decode("utf-8", "replace") if b else ""

def enc(text):
    return text.encode("utf-8")[:255]

def count():
    return lib.getHistoryCount()

def urls():
    return [dec(lib.getHistoryURL(i)) for i in range(count())]

def stack_urls(number, get_url):
    return [dec(get_url(i)) for i in range(number)]

def bookmarks():
    return [dec(lib.getBookmarkURL(i)) for i in range(lib.getBookmarkCount())]

def current_index(history, current):
    # مكان الصفحة الحالية في السجل (آخر مكان لو متكررة)
    if not current:
        return -1
    for i in range(len(history) - 1, -1, -1):
        if history[i] == current:
            return i
    return -1

def state(error=None):
    h = urls()
    cur = dec(lib.getCurrentURL())
    back = lib.getBackCount()
    forward = lib.getForwardCount()
    d = {"current": cur,
         "index": current_index(h, cur),
         "count": len(h),
         "history": h,
         "canBack": back > 0,
         "canForward": forward > 0,
         "backStack": stack_urls(back, lib.getBackURL),
         "forwardStack": stack_urls(forward, lib.getForwardURL),
         "bookmarks": bookmarks(),
         "bookmarkCount": lib.getBookmarkCount()}
    if error:
        d["error"] = error
    return d

def handle(action, args):
    url = (args.get("url") or "").strip()
    msg = None

    if action == "visit":
        if not url:
            return state("url is required")
        lib.visitPage(enc(url))

    elif action == "back":
        if not lib.goBack():
            return state("No previous page")

    elif action == "forward":
        if not lib.goForward():
            return state("No next page")

    elif action == "go":
        try:
            i = int(args.get("index"))
        except (TypeError, ValueError):
            return state("index must be a number")
        if not lib.goToHistory(i):
            return state("Index out of range")

    elif action == "delete":
        if not url:
            return state("url is required")
        if not lib.deleteHistory(enc(url)):
            return state("Website not found in History")
        msg = "Deleted from History"

    elif action == "search":
        if not url:
            return state("url is required")
        found = lib.searchHistory(enc(url))
        d = state(None if found else "Website not found in History")
        d["found"] = bool(found)
        return d

    elif action == "bookmark_add":
        if not url:
            return state("url is required")
        if not lib.addBookmark(enc(url)):
            return state("This website is already in Bookmarks")
        msg = "Added to Bookmarks"

    elif action == "bookmark_delete":
        if not url:
            return state("url is required")
        if not lib.deleteBookmark(enc(url)):
            return state("Website not found in Bookmarks")
        msg = "Deleted from Bookmarks"

    elif action == "bookmark_search":
        if not url:
            return state("url is required")
        found = lib.searchBookmark(enc(url))
        d = state(None if found else "Website not found in Bookmarks")
        d["found"] = bool(found)
        return d

    elif action == "clear":
        lib.initHistory()

    elif action in ("current", "list", "count", "state", "bookmarks"):
        pass

    else:
        return None

    d = state()
    if msg:
        d["message"] = msg
    return d

import socket, ipaddress

def is_public(url):
    try:
        host = urlparse(url).hostname
        if not host:
            return False
        for info in socket.getaddrinfo(host, None):
            ip = ipaddress.ip_address(info[4][0])
            if ip.is_private or ip.is_loopback or ip.is_link_local or ip.is_reserved:
                return False
        return True
    except Exception:
        return False

def can_embed(url):
    if not url.lower().startswith(("http://", "https://")) or not is_public(url):
        return False
    # True لو الموقع يسمح بعرضه جوه iframe
    try:
        req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"})
        with urllib.request.urlopen(req, timeout=6) as r:
            xfo = (r.headers.get("X-Frame-Options") or "").strip()
            csp = (r.headers.get("Content-Security-Policy") or "").lower()
    except Exception:
        return False
    if xfo:
        return False
    for part in csp.split(";"):
        part = part.strip()
        if part.startswith("frame-ancestors"):
            return "*" in part.split()[1:]
    return True

class H(BaseHTTPRequestHandler):
    def _send(self, code, body, ctype="application/json; charset=utf-8"):
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
        self.send_header("Access-Control-Allow-Headers", "Content-Type")
        self.end_headers()
        self.wfile.write(body)

    def _api(self, args):
        p = urlparse(self.path)
        action = p.path.strip("/").split("/")[-1]
        q = {k: v[0] for k, v in parse_qs(p.query).items()}
        q.update(args)
        with LOCK:
            r = handle(action, q)
        if r is None:
            self._send(404, b'{"error":"unknown endpoint"}')
        else:
            self._send(200, json.dumps(r).encode("utf-8"))

    def do_OPTIONS(self):
        self._send(204, b"")

    def do_GET(self):
        path = urlparse(self.path).path
        if path == "/embed":
            q = parse_qs(urlparse(self.path).query)
            ok = can_embed((q.get("url") or [""])[0])
            self._send(200, json.dumps({"ok": ok}).encode("utf-8"))
            return
        if path.startswith("/api/"):
            self._api({})
            return
        # ملفات الواجهة (index.html, style.css, script.js, browser.js)
        rel = "index.html" if path == "/" else path.lstrip("/")
        full = os.path.normpath(os.path.join(WEB, rel))
        if full.startswith(WEB) and os.path.isfile(full):
            ext = os.path.splitext(full)[1].lower()
            types = {".html": "text/html", ".css": "text/css", ".js": "text/javascript"}
            with open(full, "rb") as f:
                self._send(200, f.read(), types.get(ext, "application/octet-stream") + "; charset=utf-8")
        else:
            self._send(404, b'{"error":"not found"}')

    def do_POST(self):
        n = int(self.headers.get("Content-Length") or 0)
        try:
            args = json.loads(self.rfile.read(n) or b"{}")
        except ValueError:
            args = {}
        if not isinstance(args, dict):
            args = {}
        self._api(args)

    def log_message(self, fmt, *a):
        pass

if __name__ == "__main__":
    srv = ThreadingHTTPServer((HOST, PORT), H)
    print("Server running at http://%s:%d  (Ctrl+C to stop)" % (HOST, PORT))
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        print("Stopped.")
