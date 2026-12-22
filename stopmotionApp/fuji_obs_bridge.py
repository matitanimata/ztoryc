#!/usr/bin/env python3
"""Fujifilm X-E2 Wi-Fi bridge: live view on localhost, exposure and shutter.

Protocol facts taken from https://github.com/hkr/fuji-cam-wifi-tool (public
domain, tested by its author on an X-T10). NOT yet verified on an X-E2: every
message is logged in hex under logs/ so the first real test can be diagnosed.
Python 3 standard library only.
"""
import argparse
import os
import socket
import struct
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

CMD_PORT, EVENT_PORT, STREAM_PORT = 55740, 55741, 55742
HERE = os.path.dirname(os.path.abspath(__file__))

# Registration: message 01 00 00 00, a fixed version word and a client GUID.
HELLO = bytes.fromhex("01000000f2e4538fada5485d87b27f0bd3d5ded00278a8c0")

running = True
latest = (0, None)  # (frame number, jpeg)
frame_ready = threading.Condition()
log_file = None


def log(text, data=None):
    if data is not None:
        text += f" [{len(data)}] {data[:64].hex(' ')}"
    log_file.write(f"{time.strftime('%H:%M:%S')} {text}\n")
    log_file.flush()


def recv_exact(sock, size):
    data = b""
    while len(data) < size:
        chunk = sock.recv(size - len(data))
        if not chunk:
            raise ConnectionError("connessione chiusa dalla fotocamera")
        data += chunk
    return data


def recv_msg(sock):
    """One message: u32 length (itself included) followed by the body."""
    size = struct.unpack("<I", recv_exact(sock, 4))[0]
    if not 4 <= size <= 8 * 1024 * 1024:
        raise ConnectionError(f"lunghezza non valida: {size}")
    return recv_exact(sock, size - 4)


def send_msg(sock, body):
    log("->", body)
    sock.sendall(struct.pack("<I", len(body) + 4) + body)


class Camera:
    def __init__(self, ip):
        self.ip = ip
        self.lock = threading.Lock()  # one command in flight at a time
        self.next_id = 0
        self.event_count = 0

    def open(self, port, timeout):
        sock = socket.create_connection((self.ip, port), timeout=5)
        sock.settimeout(timeout)
        return sock

    def command(self, code, *parts, quiet=False):
        """Send a command (one message per part), return the data it sends back."""
        with self.lock:
            self.next_id += 1
            for index, part in enumerate(parts or (b"",), start=1):
                send_msg(self.cmd, struct.pack("<HHI", index, code, self.next_id) + part)
            data = b""
            while True:
                reply = recv_msg(self.cmd)
                if not quiet:
                    log("<-", reply)
                if len(reply) >= 8:
                    kind, result, reply_id = struct.unpack_from("<HHI", reply)
                    if kind == 3 and reply_id == self.next_id:
                        if result != 0x2001:
                            raise IOError(f"comando {code:#06x} rifiutato: {result:#06x}")
                        return data
                data += reply[8:]

    def connect(self):
        self.cmd = self.open(CMD_PORT, 30)  # the camera may ask for confirmation
        name = "Ztoryc".encode("utf-16le").ljust(54, b"\0")
        send_msg(self.cmd, HELLO + name)
        reply = recv_msg(self.cmd)
        log("<-", reply)
        if reply == bytes.fromhex("0500000019200000"):
            raise ConnectionError("la fotocamera ha rifiutato la registrazione")
        self.command(0x1002, b"\x01\0\0\0")
        self.command(0x1016, b"\x01\xdf\0\0", b"\x05\0")
        self.command(0x1015, b"\x24\xdf\0\0")
        self.command(0x1016, b"\x24\xdf\0\0", b"\xff\0\x02\0")
        self.command(0x902B)
        self.command(0x101C, bytes(8))  # enter camera remote mode
        self.events = self.open(EVENT_PORT, None)

    def listen_events(self):
        try:
            while running:
                log("<= evento", recv_msg(self.events))
                self.event_count += 1
        except OSError as e:
            log(f"canale eventi chiuso: {e}")

    def listen_stream(self):
        global latest
        try:
            stream = self.open(STREAM_PORT, 10)
            count = 0
            while running:
                body = recv_msg(stream)
                start, end = body.find(b"\xff\xd8"), body.rfind(b"\xff\xd9")
                if start < 0 or end < start:
                    log("stream senza JPEG", body)
                    continue
                count += 1
                if count == 1:
                    log("primo fotogramma del live view", body)
                with frame_ready:
                    latest = (count, body[start:end + 2])
                    frame_ready.notify_all()
        except OSError as e:
            log(f"live view interrotto: {e}")
            print(f"\nLive view interrotto: {e}")

    def keep_alive(self):
        # Fuji's own app polls the camera status all the time.
        while running:
            time.sleep(1)
            try:
                self.command(0x1015, b"\x12\xd2\0\0", quiet=True)
            except OSError as e:
                if running:
                    log(f"stato non disponibile: {e}")
                return

    def shoot(self, number):
        before = self.event_count
        self.command(0x100E, bytes(8))
        limit = time.time() + 8
        while self.event_count < before + 2 and time.time() < limit:
            time.sleep(0.05)
        # Only a small preview comes back; the full picture stays on the SD card.
        try:
            preview = self.command(0x9022)
            start = preview.find(b"\xff\xd8")
            if start >= 0:
                folder = os.path.join(HERE, "captures")
                os.makedirs(folder, exist_ok=True)
                name = f"preview_{time.strftime('%Y%m%d_%H%M%S')}_{number:04d}.jpg"
                with open(os.path.join(folder, name), "wb") as f:
                    f.write(preview[start:])
        except OSError as e:
            log(f"anteprima non ricevuta: {e}")

    def settings(self):
        """Current camera state as {property code: raw value}."""
        data = self.command(0x1015, b"\x12\xd2\0\0")
        if len(data) < 2:
            raise IOError("stato della fotocamera non ricevuto")
        count = min(struct.unpack_from("<H", data)[0], (len(data) - 2) // 6)
        return dict(struct.unpack_from("<HI", data, 2 + i * 6) for i in range(count))

    def step(self, code, up):
        """One click: 0x902c shutter (up = faster), 0x902d aperture (up = closer)."""
        self.command(code, bytes([1 if up else 0, 0, 0, 0]))

    def set_iso(self, iso):
        self.command(0x1016, struct.pack("<I", 0xD02A), struct.pack("<I", iso))

    def close(self):
        try:
            self.command(0x1003)
            self.cmd.sendall(struct.pack("<II", 8, 0xFFFFFFFF))
        except OSError as e:
            log(f"chiusura: {e}")
        self.cmd.close()


shot_lock = threading.Lock()
shot_number = 0


def take_picture(camera):
    global shot_number
    with shot_lock:
        camera.shoot(shot_number + 1)
        shot_number += 1
        return shot_number


def describe(values):
    """Exposure in readable form, from the raw status values."""
    parts = []
    if 0xD240 in values:
        raw = values[0xD240]
        seconds = (raw & 0x0FFFFFFF) / 1000
        parts.append(f"tempo 1/{seconds:g}" if raw >> 31 else f"tempo {seconds:g}s")
    if 0x5007 in values:
        parts.append(f"f/{values[0x5007] / 100:g}")
    if 0xD02A in values:
        raw = values[0xD02A]
        auto = " (auto)" if raw >> 31 else ""
        parts.append(f"ISO {raw & 0x00FFFFFF}{auto}")
    return "  ".join(parts) or "nessun dato di esposizione"


STEPS = {"t+": (0x902C, True), "t-": (0x902C, False),
         "d+": (0x902D, True), "d-": (0x902D, False)}

HELP = """INVIO = scatta (su SD)      i = leggi l'esposizione
t+ / t- = tempo piu' veloce / piu' lento
d+ / d- = diaframma piu' chiuso / piu' aperto
iso 400 = imposta gli ISO   q = esci
"""


def run_command(camera, line):
    words = line.split()
    if not words:
        print(f"Scatto #{take_picture(camera)} inviato")
        return
    if words[0] in STEPS:
        camera.step(*STEPS[words[0]])
    elif words[0] == "iso" and len(words) == 2 and words[1].isdigit():
        camera.set_iso(int(words[1]))
    elif words[0] != "i":
        print(HELP)
        return
    # Always read back: the camera has the last word on what it accepted.
    print(describe(camera.settings()))


class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path != "/video.mjpg":
            return self.send_error(404)
        self.send_response(200)
        self.send_header("Content-Type", "multipart/x-mixed-replace; boundary=frame")
        self.end_headers()
        seen = 0
        try:
            while running:
                with frame_ready:
                    frame_ready.wait_for(lambda: latest[0] != seen, timeout=1)
                    number, jpg = latest
                if number == seen:
                    continue
                seen = number
                self.wfile.write(b"--frame\r\nContent-Type: image/jpeg\r\n"
                                 b"Content-Length: %d\r\n\r\n" % len(jpg))
                self.wfile.write(jpg + b"\r\n")
        except (BrokenPipeError, ConnectionResetError):
            pass

    def do_POST(self):
        # A web page always sends Origin: refuse it, or any site could shoot.
        if self.path != "/capture" or self.headers.get("Origin"):
            return self.send_error(403)
        try:
            number = take_picture(self.server.camera)
        except OSError as e:
            log(f"scatto fallito: {e}")
            return self.send_error(502)
        self.send_response(200)
        self.send_header("Content-Length", "0")
        self.end_headers()
        print(f"\nScatto #{number} (da HTTP)")

    def log_message(self, format, *args):
        pass


def main():
    global running, log_file
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--ip", default="192.168.0.1")
    parser.add_argument("--http-port", type=int, default=8080)
    args = parser.parse_args()

    os.makedirs(os.path.join(HERE, "logs"), exist_ok=True)
    log_path = os.path.join(HERE, "logs", time.strftime("%Y%m%d_%H%M%S.log"))
    log_file = open(log_path, "w")
    print(f"Log: {log_path}")

    camera = Camera(args.ip)
    print("Connessione alla fotocamera (se chiede conferma, premi OK)...")
    try:
        camera.connect()
    except OSError as e:
        log(f"connessione fallita: {e}")
        print(f"Errore: {e}\nIl Mac e' sul Wi-Fi 'FUJIFILM-X-E2-...'?")
        return 1

    server = ThreadingHTTPServer(("127.0.0.1", args.http_port), Handler)
    server.daemon_threads = True
    server.camera = camera
    for target in (camera.listen_events, camera.listen_stream,
                   camera.keep_alive, server.serve_forever):
        threading.Thread(target=target, daemon=True).start()

    print(f"Live view: http://127.0.0.1:{args.http_port}/video.mjpg")
    print(HELP)
    try:
        while (line := input("> ").strip().lower()) != "q":
            try:
                run_command(camera, line)
            except OSError as e:
                log(f"comando '{line}' fallito: {e}")
                print(f"NON riuscito: {e}")
    except (KeyboardInterrupt, EOFError):
        print()
    running = False
    server.shutdown()
    camera.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
