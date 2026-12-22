import socket
import struct
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

FUJI_IP = "192.168.0.1"
CMD_PORT = 55740
STREAM_PORT = 55742
LOCAL_HTTP_PORT = 8080

latest_frame = None
frame_lock = threading.Lock()
running = True

def build_packet(pkt_type, payload=b""):
    return struct.pack("<II", 8 + len(payload), pkt_type) + payload

def send_ptp_cmd(sock, op_code, tx_id, params=()):
    payload = struct.pack("<IHII", 1, op_code, tx_id, *params[:1])
    if len(params) > 1:
        payload += struct.pack("<" + "I" * (len(params) - 1), *params[1:])
    sock.sendall(build_packet(6, payload))
    time.sleep(0.08)
    try:
        return sock.recv(4096)
    except socket.timeout:
        return b""

def connect_xe2():
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.settimeout(5.0)
    sock.connect((FUJI_IP, CMD_PORT))

    # 1. Handshake PTP/IP
    guid = b"\x01\x02\x03\x04\x05\x06\x07\x08\x09\x0a\x0b\x0c\x0d\x0e\x0f\x10"
    name = "MacMiniM4".encode("utf-16le") + b"\x00\x00"
    init_payload = guid + name + struct.pack("<I", 0x00010000)
    sock.sendall(build_packet(1, init_payload))
    if len(sock.recv(1024)) < 12:
        raise ConnectionError("Handshake rifiutato dalla X-E2.")

    # 2. OpenSession (0x1002)
    send_ptp_cmd(sock, 0x1002, 1, (1,))

    # 3. Abilita Live View su porta UDP 55742 (SetDevicePropValue 0x1016 -> 0xD16B)
    prop_header = struct.pack("<IHII", 1, 0x1016, 2, 0xD16B)
    sock.sendall(build_packet(6, prop_header))
    time.sleep(0.05)
    prop_data = struct.pack("<IHII", 2, 0x1016, 2, STREAM_PORT)
    sock.sendall(build_packet(9, prop_data))
    time.sleep(0.05)
    sock.sendall(build_packet(12, struct.pack("<II", 2, 0)))
    time.sleep(0.1)
    try:
        sock.recv(4096)
    except socket.timeout:
        pass

    return sock

def udp_stream_listener():
    global latest_frame
    udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    udp.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    udp.bind(("0.0.0.0", STREAM_PORT))
    udp.settimeout(1.0)

    while running:
        try:
            data, _ = udp.recvfrom(65535)
            start = data.find(b"\xff\xd8")
            end = data.find(b"\xff\xd9")
            if start != -1 and end != -1 and end > start:
                jpg = data[start : end + 2]
                with frame_lock:
                    latest_frame = jpg
        except socket.timeout:
            continue
        except Exception:
            break
    udp.close()

class MJPEGHandler(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path != "/video.mjpg":
            self.send_response(404)
            self.end_headers()
            return

        self.send_response(200)
        self.send_header("Content-Type", "multipart/x-mixed-replace; boundary=frame")
        self.end_headers()

        try:
            while running:
                with frame_lock:
                    frame = latest_frame
                if frame:
                    self.wfile.write(b"--frame\r\n")
                    self.wfile.write(b"Content-Type: image/jpeg\r\n\r\n")
                    self.wfile.write(frame + b"\r\n")
                time.sleep(0.04)
        except (BrokenPipeError, ConnectionResetError):
            pass

    def log_message(self, format, *args):
        pass

def main():
    global running
    print("1. Connessione Wi-Fi alla Fujifilm X-E2...")
    try:
        sock = connect_xe2()
    except Exception as e:
        print(f"Errore: {e}")
        print("Assicurati che il Mac sia connesso al Wi-Fi 'FUJIFILM-X-E2-...'")
        return

    threading.Thread(target=udp_stream_listener, daemon=True).start()
    server = ThreadingHTTPServer(("127.0.0.1", LOCAL_HTTP_PORT), MJPEGHandler)
    threading.Thread(target=server.serve_forever, daemon=True).start()

    print(f"2. Stream Live View attivo su: http://127.0.0.1:{LOCAL_HTTP_PORT}/video.mjpg")
    print("3. Aggiungi questo URL in OBS come 'Sorgente multimediale' (o 'Browser').")
    print("\n--- COMANDI ---")
    print("Premi INVIO per scattare una foto su SD | Scrivi 'q' + INVIO per uscire\n")

    tx_id = 3
    shot = 1
    while True:
        cmd = input(f"[Fotogramma #{shot}] > ")
        if cmd.strip().lower() == "q":
            break
        send_ptp_cmd(sock, 0x100E, tx_id, (0, 0))
        print(f"Scatto #{shot} salvato su SD!")
        tx_id += 1
        shot += 1

    running = False
    server.shutdown()
    sock.close()
    print("Chiuso.")

if __name__ == "__main__":
    main()
