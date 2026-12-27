"""Experimental, explicitly started USB Bitcoin SHA256d worker for Infinite Dungeon."""
import argparse
import hashlib
import json
import socket
import ssl
import struct
import time
from decimal import Decimal
from urllib.parse import urlparse

DIFF1 = 0xFFFF << 208


def sha256d(data):
    return hashlib.sha256(hashlib.sha256(data).digest()).digest()


def swap_words(data):
    if len(data) % 4:
        raise ValueError("Invalid word length")
    return b"".join(data[i:i + 4][::-1] for i in range(0, len(data), 4))


def share_target(difficulty):
    d = Decimal(str(difficulty))
    if not d.is_finite() or d <= 0:
        raise ValueError("Invalid pool difficulty")
    numerator, denominator = d.as_integer_ratio()
    return min((1 << 256) - 1, DIFF1 * denominator // numerator).to_bytes(32, "big")


def make_header(job, extranonce1, extranonce2):
    job_id, prevhash, coinbase1, coinbase2, branches, version, bits, ntime, _ = job
    root = sha256d(bytes.fromhex(coinbase1 + extranonce1 + extranonce2 + coinbase2))
    for branch in branches:
        root = sha256d(root + bytes.fromhex(branch))
    header = (bytes.fromhex(version)[::-1] + swap_words(bytes.fromhex(prevhash))
              + root + bytes.fromhex(ntime)[::-1] + bytes.fromhex(bits)[::-1]
              + struct.pack("<I", 0))
    if len(header) != 80:
        raise ValueError("Invalid pool job")
    return header


class Board:
    def __init__(self, port):
        import serial
        self.port = serial.Serial(port=None, baudrate=115200, timeout=0.25, write_timeout=3)
        self.port.dtr = False
        self.port.rts = False
        self.port.port = port
        self.port.open()
        time.sleep(1)
        self.port.reset_input_buffer()
        self.request_id = 0

    def call(self, command, payload=None):
        for attempt in range(3):
            self.request_id += 1
            request = {"type": command, "requestId": self.request_id, "payload": payload or {}}
            frame = (json.dumps(request, separators=(",", ":")) + "\n").encode()
            try:
                # A newline clears any incomplete frame left by an interrupted write.
                self.port.write(b"\n")
                for offset in range(0, len(frame), 16):
                    self.port.write(frame[offset:offset + 16])
                    time.sleep(0.025)
                deadline = time.monotonic() + 5
                line = bytearray()
                while time.monotonic() < deadline:
                    byte = self.port.read(1)
                    if byte == b"\n":
                        try:
                            response = json.loads(line)
                        except (ValueError, UnicodeError):
                            response = {}
                        line.clear()
                        if response.get("requestId") == self.request_id and response.get("type") == "RESPONSE":
                            if not response.get("success"):
                                raise RuntimeError(response.get("error", "Board rejected request"))
                            return response.get("data", {})
                    elif byte:
                        line.extend(byte)
                        if len(line) > 16384:
                            line.clear()
            except OSError:
                self.port.close()
                time.sleep(1)
                self.port.open()
            if attempt < 2:
                print("USB timeout; retrying...", flush=True)
        raise TimeoutError("LilyGO did not respond after 3 attempts")

    def close(self):
        try:
            self.call("MINING_STOP")
        except (OSError, TimeoutError, RuntimeError):
            pass
        finally:
            self.port.close()


def run(args):
    url = urlparse(args.pool)
    if url.scheme not in ("stratum+tcp", "stratum+ssl") or not url.hostname or not url.port:
        raise ValueError("Use stratum+tcp://host:port or stratum+ssl://host:port")
    board = Board(args.port)
    sock = None
    try:
        sock = socket.create_connection((url.hostname, url.port), timeout=10)
        if url.scheme == "stratum+ssl":
            sock = ssl.create_default_context().wrap_socket(sock, server_hostname=url.hostname)
        sock.settimeout(0.25)
        seq = 0

        def send(method, params):
            nonlocal seq
            seq += 1
            sock.sendall((json.dumps({"id": seq, "method": method, "params": params}) + "\n").encode())
            return seq

        subscribe = send("mining.subscribe", ["InfiniteDungeon/experimental"])
        authorize = send("mining.authorize", [args.user, args.password])
        extranonce1, size = None, 0
        difficulty = Decimal(1)
        job, header, extra2, job_target = None, None, None, None
        extra_counter = 0
        authorized = False
        pending = set()
        buffer = b""
        next_status = 0.0
        last_hashes = None
        last_sample = time.monotonic()

        def start_job(new_job):
            nonlocal job, header, extra2, extra_counter, job_target
            if extranonce1 is None or not 1 <= size <= 16:
                return
            job = new_job
            extra2 = (extra_counter % (1 << (8 * size))).to_bytes(size, "big").hex()
            extra_counter += 1
            header = make_header(job, extranonce1, extra2)
            job_target = share_target(difficulty)
            board.call("MINING_JOB", {"header": header.hex(),
                                     "target": job_target.hex(), "nonce": 0})
            print("New pool job", job[0], flush=True)

        waiting_job = None
        while True:
            try:
                chunk = sock.recv(8192)
                if not chunk:
                    raise ConnectionError("Pool disconnected")
                buffer += chunk
                if len(buffer) > 1_000_000:
                    raise ValueError("Pool message too large")
            except socket.timeout:
                pass
            while b"\n" in buffer:
                line, buffer = buffer.split(b"\n", 1)
                if not line.strip():
                    continue
                message = json.loads(line)
                method, params = message.get("method"), message.get("params", [])
                ident = message.get("id")
                if ident == subscribe:
                    result = message.get("result")
                    if not result or len(result) < 3:
                        raise RuntimeError("Pool subscription failed")
                    extranonce1, size = result[1], int(result[2])
                elif ident == authorize:
                    if not message.get("result"):
                        raise RuntimeError("Pool authorization failed")
                    authorized = True
                elif ident in pending:
                    pending.remove(ident)
                    print("Share accepted" if message.get("result") else "Share rejected", flush=True)
                elif method == "mining.set_difficulty":
                    difficulty = Decimal(str(params[0]))
                    share_target(difficulty)
                elif method == "mining.set_extranonce":
                    extranonce1, size = params[0], int(params[1])
                elif method == "mining.notify":
                    waiting_job = params
            if waiting_job and authorized and extranonce1 is not None:
                start_job(waiting_job)
                waiting_job = None
            now = time.monotonic()
            if now >= next_status:
                status = board.call("MINING_STATUS")
                if last_hashes is None:
                    last_hashes = int(status.get("hashes", 0))
                    last_sample = now
                if status.get("found") and job and header:
                    nonce = int(status["nonce"])
                    candidate = header[:76] + struct.pack("<I", nonce)
                    if int.from_bytes(sha256d(candidate), "little") <= int.from_bytes(job_target, "big"):
                        pending.add(send("mining.submit", [args.user, job[0], extra2, job[7], f"{nonce:08x}"]))
                    board.call("MINING_JOB", {"header": header.hex(), "target": job_target.hex(),
                                             "nonce": int(status["nextNonce"])})
                elif job and not status.get("active") and not status.get("thermalPause"):
                    if status.get("nextNonce") == 0xFFFFFFFF:
                        start_job(job)
                    else:
                        board.call("MINING_JOB", {"header": header.hex(), "target": job_target.hex(),
                                                 "nonce": int(status["nextNonce"])})
                elapsed = now - last_sample
                if elapsed >= 5:
                    count = int(status.get("hashes", 0))
                    print(f"{(count-last_hashes)/elapsed:.0f} H/s | {status.get('temperature', 0):.1f} C"
                          + (" | thermal pause" if status.get("thermalPause") else ""), flush=True)
                    last_hashes, last_sample = count, now
                next_status = now + 2
    finally:
        if sock:
            sock.close()
        board.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True, help="USB serial port, e.g. COM5")
    parser.add_argument("--pool", required=True, help="Pool Stratum URL")
    parser.add_argument("--user", required=True, help="Pool worker name or payout identifier")
    parser.add_argument("--password", default="x", help="Pool worker password, if required")
    try:
        run(parser.parse_args())
    except KeyboardInterrupt:
        print("Mining stopped.")
    except (OSError, ValueError, RuntimeError, TimeoutError) as exc:
        parser.exit(1, f"Mining stopped: {exc}\n")
