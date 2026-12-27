#!/usr/bin/env python3
"""Fuji Wi-Fi report: does Ztoryc stop motion work with your camera?

Connects to a Fujifilm camera over its own Wi-Fi, reads what it reports, takes
ONE photo, downloads it, and writes a text report to send to the developers.
It deletes nothing and changes none of your settings.

    python3 fuji_report.py

Start-up sequence as documented by libfuji (MIT, Daniel Cook,
https://github.com/petabyt/libfuji); no code of it is used.
"""
import argparse
import os
import platform
import select
import socket
import struct
import sys
import time

SCRIPT_VERSION = 1

OPEN_SESSION, CLOSE_SESSION = 0x1002, 0x1003
GET_INFO, CAPTURE, GET_PROP, SET_PROP = 0x1008, 0x100E, 0x1015, 0x1016
END_OPEN_CAPTURE, GET_PARTIAL, OPEN_CAPTURE = 0x1018, 0x101B, 0x101C
GET_PREVIEW, CAPABILITIES = 0x9022, 0x902B
PREVIEW_READY = 0xC001
OK = 0x2001

EVENTS, OBJECT_COUNT, FULL_SIZE = 0xD212, 0xD222, 0xD227
CAMERA_STATE, CLIENT_STATE = 0xDF00, 0xDF01
IMAGE_VERSION, REMOTE_VERSION, VIEW_VERSION = 0xDF22, 0xDF24, 0xDF25
REMOTE_MODE, GALLERY_MODE, REMOTE_STATE = 5, 11, 6
OUR_REMOTE_VERSION, OUR_VIEW_VERSION = 0x2000C, 5
CHUNK = 0x100000
LARGEST = 100 * CHUNK  # no packet or photo is bigger than this

NETWORK_ERRORS = (OSError, ValueError, struct.error)


class Report:
    """Every line goes to the screen and to the file at once, so that a run
    that hangs or is interrupted still says where it stopped."""

    def __init__(self, folder):
        self.folder = folder
        self.path = os.path.join(folder, "report.txt")
        self.summary = []
        with open(self.path, "w", encoding="utf-8"):
            pass

    def log(self, text):
        print(text, flush=True)
        with open(self.path, "a", encoding="utf-8") as f:
            f.write(text + "\n")

    def step(self, title):
        self.log("\n--- " + title)

    def result(self, name, value):
        self.summary.append("%s: %s" % (name, value))
        self.log("RESULT %s: %s" % (name, value))

    def save(self, name, data):
        with open(os.path.join(self.folder, name), "wb") as f:
            f.write(data)


def jpeg_size(data):
    """Width and height read from the JPEG header, or None."""
    at = 2
    while data[:2] == b"\xff\xd8" and at + 9 < len(data):
        if data[at] != 0xFF:
            break
        marker = data[at + 1]
        if 0xC0 <= marker <= 0xCF and marker not in (0xC4, 0xC8, 0xCC):
            height, width = struct.unpack(">HH", data[at + 5:at + 9])
            return width, height
        at += 2 + struct.unpack(">H", data[at + 2:at + 4])[0]
    return None


def size_text(data):
    size = jpeg_size(data)
    return ("%dx%d" % size if size else "not a JPEG") + ", %d bytes" % len(data)


def ptp_string(data, offset):
    """One byte of length, then UTF-16 with a final zero."""
    if offset >= len(data):
        return "", offset
    end = offset + 1 + data[offset] * 2
    text = data[offset + 1:end].decode("utf-16-le", "replace")
    return text.rstrip("\0"), end


class Camera:
    def __init__(self, report, address, port):
        self.report, self.address, self.port = report, address, port
        self.command_sock = self.event_sock = self.video_sock = None
        self.tid = 0
        self.live = None        # transaction of the open live view
        self.card_count = None  # as last reported by the camera

    def connect_socket(self, port, timeout):
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        # macOS only, for tests: force the Wi-Fi when the home network uses the
        # same addresses as the camera (25 = IP_BOUND_IF)
        interface = os.environ.get("FUJI_IF")
        if interface and sys.platform == "darwin":
            sock.setsockopt(socket.IPPROTO_IP, 25,
                            socket.if_nametoindex(interface))
        sock.settimeout(timeout)
        try:
            sock.connect((self.address, port))
        except OSError:
            sock.close()
            raise
        return sock

    @staticmethod
    def read(sock, count):
        data = bytearray()
        while len(data) < count:
            piece = sock.recv(min(count - len(data), 65536))
            if not piece:
                raise OSError("the camera closed the connection")
            data += piece
        return bytes(data)

    def packet(self, sock):
        size = struct.unpack("<I", self.read(sock, 4))[0]
        if not 4 <= size <= LARGEST:
            raise ValueError("impossible packet size %d" % size)
        return self.read(sock, size - 4)

    def hello(self):
        guid = struct.pack("<IIII", 0x5D48A5AD, 0x0B7FB287, 0xD0DED5D3, 0)
        body = struct.pack("<II", 1, 0x8F53E4F2) + guid
        body += "Ztoryc".encode("utf-16-le")
        message = struct.pack("<I", 82) + body.ljust(78, b"\0")
        for attempt in range(1, 6):
            try:
                self.command_sock = self.connect_socket(self.port, 5)
                self.command_sock.sendall(message)
                reply = self.packet(self.command_sock)
                self.report.log("greeting %d: %s" % (attempt, reply.hex()))
                if reply[:1] == b"\x02":
                    name = reply[-54:].decode("utf-16-le", "ignore")
                    self.report.result("name in the greeting", "".join(
                        c for c in name if c.isascii() and c.isprintable()))
                    return True
            except NETWORK_ERRORS as e:
                self.report.log("greeting %d: %s" % (attempt, e))
            self.drop()
            time.sleep(3)
        return False

    def command(self, code, params=(), data=None, wait=10, quiet=False):
        """Returns (response code, data received)."""
        self.tid += 1
        body = struct.pack("<HHI", 1, code, self.tid)
        body += b"".join(struct.pack("<I", p) for p in params)
        self.command_sock.settimeout(wait)
        self.command_sock.sendall(struct.pack("<I", len(body) + 4) + body)
        if data is not None:
            body = struct.pack("<HHI", 2, code, self.tid) + data
            self.command_sock.sendall(struct.pack("<I", len(body) + 4) + body)
        received = b""
        while True:
            reply = self.packet(self.command_sock)
            kind, result = struct.unpack("<HH", reply[:4])
            if kind == 2:
                received = reply[8:]
                continue
            if not quiet or result != OK:
                self.report.log("command %04x %s -> %04x, %d bytes %s" % (
                    code, ["%x" % p for p in params], result, len(received),
                    received[:16].hex()))
            return result, received

    def get(self, prop):
        result, data = self.command(GET_PROP, (prop,))
        if result != OK or len(data) < 2:
            return None
        return int.from_bytes(data[:4], "little")

    def set(self, prop, value, size, wait=10):
        self.report.log("set %04x = %x" % (prop, value))
        return self.command(SET_PROP, (prop,),
                            value.to_bytes(size, "little"), wait)[0]

    def events(self):
        result, data = self.command(GET_PROP, (EVENTS,), quiet=True)
        found = {}
        if result == OK and len(data) >= 2:
            for n in range(struct.unpack("<H", data[:2])[0]):
                entry = data[2 + n * 6:8 + n * 6]
                if len(entry) == 6:
                    code, value = struct.unpack("<HI", entry)
                    found[code] = value
        if found:
            self.report.log("events: " + " ".join(
                "%04x=%x" % e for e in found.items()))
        if OBJECT_COUNT in found:
            self.card_count = found[OBJECT_COUNT]
        return found

    def event_codes(self, wait):
        """Codes waiting on the event connection."""
        codes, sock = [], self.event_sock
        while sock and select.select([sock], [], [], wait)[0]:
            data = sock.recv(65536)
            if not data:
                break
            self.report.log("event channel: %d bytes %s"
                            % (len(data), data[:32].hex()))
            while len(data) >= 8:  # two may arrive together
                size, _, code = struct.unpack("<IHH", data[:8])
                codes.append(code)
                data = data[max(size, 8):]
            wait = 0
        return codes

    def start(self):
        time.sleep(0.05)  # a pause is needed before opening the session
        self.tid = 0
        self.command(OPEN_SESSION, (1,))
        self.report.log("Waiting for the camera: press OK on it if it asks.")
        state, end = None, time.time() + 60
        while not state and time.time() < end:
            state = self.events().get(CAMERA_STATE)
            time.sleep(0.1)
        if not state:
            raise OSError("the camera did not become ready")

        self.report.result("view version", self.hex_of(self.get(VIEW_VERSION)))
        version = self.get(REMOTE_VERSION)
        self.report.result("remote version", self.hex_of(version))
        self.set(CLIENT_STATE, REMOTE_MODE, 2, wait=60)
        self.events()
        if version is not None:
            self.set(REMOTE_VERSION, OUR_REMOTE_VERSION, 4)
        else:
            image = self.get(IMAGE_VERSION)
            self.report.result("image version", self.hex_of(image))
            if image is not None:
                self.set(IMAGE_VERSION, image, 4)
        self.start_live()

    @staticmethod
    def hex_of(value):
        return "none" if value is None else hex(value)

    def start_live(self):
        transaction = self.tid + 1
        result, _ = self.command(OPEN_CAPTURE, (0, 0), wait=20)
        if result != OK:
            raise OSError("the camera refused to start live view")
        self.live = transaction
        self.events()

    def stop_live(self):
        if self.live:
            self.events()
            self.command(END_OPEN_CAPTURE, (self.live,))
            self.live = None

    def open_channels(self):
        for name, port in (("event_sock", self.port + 1),
                           ("video_sock", self.port + 2)):
            for attempt in range(20):
                try:
                    setattr(self, name, self.connect_socket(port, 5))
                    break
                except OSError as e:
                    error = e
                    time.sleep(0.2)
            else:
                raise OSError("port %d does not open: %s" % (port, error))

    def live_view(self, label, frames=30):
        count, start, first = 0, time.time(), None
        try:
            while count < frames and time.time() < start + 20:
                frame = self.packet(self.video_sock)
                jpeg = frame.find(b"\xff\xd8")
                if jpeg >= 0:
                    first = first or frame[jpeg:]
                    count += 1
        except NETWORK_ERRORS as e:
            self.report.log("live view interrupted: %s" % e)
        if not first:
            self.report.result(label, "no frames")
            return
        self.report.save(label.replace(" ", "_") + ".jpg", first)
        self.report.result(label, "%s, %d frames, %.1f per second" % (
            size_text(first), count, count / (time.time() - start)))

    def shoot(self):
        """One photo; returns True if the camera took it."""
        self.event_codes(0)
        self.events()
        before = self.card_count
        self.report.result("photos on card before (as reported)", before)
        start = time.time()
        result, _ = self.command(CAPTURE, (0, 0), wait=20)
        if result != OK:
            self.report.result("shot", "refused (%04x)" % result)
            return False
        codes = []
        while PREVIEW_READY not in codes and time.time() < start + 10:
            codes += self.event_codes(0.25)
        if PREVIEW_READY not in codes:
            self.report.result("shot", "no 'preview ready' within 10 s")
            return False
        self.report.result("shot", "preview ready after %.1f s"
                           % (time.time() - start))
        # the camera waits until the preview has been fetched
        _, preview = self.command(GET_PREVIEW, wait=20)
        if preview:
            self.report.save("preview.jpg", preview)
        self.report.result("preview", size_text(preview))
        self.event_codes(1.0)
        self.events()
        self.report.result("photos on card after the shot (as reported)",
                           self.card_count)
        return True

    def photo_info(self, handle):
        result, info = self.command(GET_INFO, (handle,), wait=30, quiet=True)
        if result != OK or len(info) < 53:
            return None
        name, after = ptp_string(info, 52)
        date, _ = ptp_string(info, after)
        return name, date, struct.unpack("<I", info[8:12])[0]

    def gallery(self):
        """Leaves live view, finds the newest photo and downloads it."""
        self.stop_live()
        self.set(CAMERA_STATE, REMOTE_STATE, 2)
        self.events()
        self.events()
        self.set(CLIENT_STATE, GALLERY_MODE, 2, wait=60)
        self.events()
        self.get(VIEW_VERSION)
        self.set(VIEW_VERSION, OUR_VIEW_VERSION, 4)
        self.events()
        count = self.card_count
        self.report.result("photos on card in the gallery", count)
        if not count:
            return

        self.set(FULL_SIZE, 1, 2)
        photos = []
        for handle in sorted({1, 2, 3, count - 2, count - 1, count}):
            if not 1 <= handle <= count:
                continue
            info = self.photo_info(handle)
            if info:
                name, date, size = info
                self.report.log("photo %d: %s, %s, %d bytes"
                                % (handle, name, date, size))
                photos.append((date, name, handle, size))
        jpegs = [p for p in photos if p[1].upper().endswith(".JPG")]
        if jpegs:
            date, name, handle, size = max(jpegs)
            self.report.result("newest photo", "number %d of %d (%s)"
                               % (handle, count, name))
            self.download(handle, size)
        else:
            self.report.result("newest photo", "no JPEG found")
        self.set(FULL_SIZE, 0, 2)

    def download(self, handle, size):
        if not 0 < size < LARGEST:
            self.report.result("download", "impossible size %d" % size)
            return
        photo, start = bytearray(), time.time()
        while len(photo) < size:
            result, piece = self.command(
                GET_PARTIAL,
                (handle, len(photo), min(CHUNK, size - len(photo))),
                wait=60, quiet=True)
            if result != OK or not piece:
                break
            photo += piece
        self.report.save("photo.jpg", bytes(photo))
        self.report.result("download", "%s of %d, %.1f s" % (
            size_text(bytes(photo)), size, time.time() - start))

    def back_to_remote(self):
        self.set(CAMERA_STATE, REMOTE_STATE, 2)
        self.events()
        self.set(CLIENT_STATE, REMOTE_MODE, 2, wait=60)
        self.get(REMOTE_VERSION)
        self.set(REMOTE_VERSION, OUR_REMOTE_VERSION, 4)
        self.events()
        self.start_live()

    def capabilities(self):
        """What the camera says can be set. Read only."""
        result, data = self.command(CAPABILITIES, wait=20)
        if result != OK:
            self.report.result("settings list", "not available (%04x)" % result)
            return
        codes, at = [], 4
        while at + 4 <= len(data):
            size = struct.unpack("<I", data[at:at + 4])[0]
            if size < 9 or at + size > len(data):
                break
            codes.append("%04x" % struct.unpack("<H", data[at + 4:at + 6])[0])
            at += size
        self.report.result("settings list", " ".join(codes) or "empty")
        self.report.log("settings data: " + data.hex())

    def drop(self):
        for name in ("command_sock", "event_sock", "video_sock"):
            sock = getattr(self, name)
            if sock:
                sock.close()
                setattr(self, name, None)

    def close(self):
        try:
            if self.command_sock:
                if self.live:
                    self.command(END_OPEN_CAPTURE, (self.live,), wait=5)
                self.command(CLOSE_SESSION, wait=5)
        except NETWORK_ERRORS as e:
            self.report.log("closing: %s" % e)
        self.live = None
        self.drop()


def connect(report, address, port):
    """The camera now and then ignores a start-up command: a new connection
    gets through."""
    for attempt in range(1, 4):
        camera = Camera(report, address, port)
        if not camera.hello():
            return None
        try:
            camera.start()
            return camera
        except NETWORK_ERRORS as e:
            report.log("start attempt %d failed: %s" % (attempt, e))
            camera.drop()
            time.sleep(3)
    return None


def run(report, address, port):
    report.step("connection")
    camera = connect(report, address, port)
    if not camera:
        report.result("outcome", "no connection")
        report.log("Check that this computer is on the camera's Wi-Fi, unplug "
                   "any network cable, turn the camera off and on, try again.")
        return
    stage = "opening the live view channel"
    try:
        camera.open_channels()
        for stage, action in (
                ("live view", lambda: camera.live_view("live view")),
                ("shot", camera.shoot),
                ("live view after the shot",
                 lambda: camera.live_view("live view after shot", 10)),
                ("download", camera.gallery),
                ("back to live view", camera.back_to_remote),
                ("live view again",
                 lambda: camera.live_view("live view after download", 10)),
                ("settings list", camera.capabilities)):
            report.step(stage)
            action()
        report.result("outcome", "all steps run")
    except KeyboardInterrupt:
        report.result("outcome", "interrupted during: " + stage)
    except NETWORK_ERRORS as e:
        report.result("outcome", "stopped during: %s (%s)" % (stage, e))
    except Exception as e:  # no traceback: it would show folders of this PC
        report.result("outcome", "script error during: %s (%s)"
                      % (stage, type(e).__name__))
    finally:
        camera.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--address", default="192.168.0.1")
    parser.add_argument("--port", type=int, default=55740)
    parser.add_argument("--model", help="camera model, e.g. X-T1")
    parser.add_argument("--firmware", help="camera firmware version")
    args = parser.parse_args()

    print("This takes ONE photo with your camera. Use a card with nothing "
          "important on it, set the camera to JPEG (no RAW), and close the "
          "Fuji phone app.")
    try:
        model = args.model or input("Camera model (e.g. X-T1): ").strip()
        firmware = args.firmware or input(
            "Firmware version (empty if unknown): ").strip()
    except (EOFError, KeyboardInterrupt):
        return

    folder = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                          "fuji-report-" + time.strftime("%Y%m%d-%H%M%S"))
    os.makedirs(folder, exist_ok=True)
    report = Report(folder)
    report.log("Fuji Wi-Fi report, script version %d" % SCRIPT_VERSION)
    report.log("model: %s | firmware: %s" % (model, firmware or "unknown"))
    report.log("computer: %s %s, Python %s" % (
        platform.system(), platform.release(), platform.python_version()))

    run(report, args.address, args.port)

    report.log("\n=== SUMMARY ===")
    for line in report.summary:
        report.log(line)
    print("\nDone. Please send this file:\n  %s\nThe pictures next to it stay "
          "with you: look at them and tell us if they are right." % report.path)


if __name__ == "__main__":
    main()
