import threading
import time
import serial

# "COM3" / "/dev/ttyS2"
DEFAULT_PORT = "COM3"

MOVE_COMMANDS = {
    "FORCE_STOP": 0, "STOP": 0, "STANDING": 1, "LIE_DOWN": 2,
    "WAVE": 3, "OCTOPUS": 4, "PURRING": 5, "SWIMMING": 6,
    "PUSHUPS": 7, "WALKING_F": 8, "WALKING_B": 9,
    "ROTATION_CW": 10, "ROTATION_ACW": 11,
}


class RobotSerial:
    def __init__(self, on_message=None):
        self.link = None
        self.lock = threading.RLock()
        self.on_message = on_message
        self._reader_thread = None
        self._stop_reader = threading.Event()

    def connect(self):
        with self.lock:
            if self.link and self.link.is_open:
                return True
            try:
                self.link = serial.Serial(DEFAULT_PORT, 115200, timeout=0.5)
                print(f"[SERIAL] Connesso su {DEFAULT_PORT}")
                self._start_reader()
                return True
            except Exception as e:
                print(f"[SERIAL ERROR] {DEFAULT_PORT}: {e}")
                return False

    def _start_reader(self):
        if self._reader_thread and self._reader_thread.is_alive():
            return
        self._stop_reader.clear()
        self._reader_thread = threading.Thread(target=self._read_loop, daemon=True)
        self._reader_thread.start()

    def _read_loop(self):
        while not self._stop_reader.is_set():
            line = None
            try:
                with self.lock:
                    if self.link and self.link.is_open and self.link.in_waiting > 0:
                        raw = self.link.readline()
                        if raw:
                            line = raw.decode(errors="replace").strip()
            except Exception as e:
                print(f"[SERIAL READ ERROR] {e}")
                time.sleep(0.5)
                continue

            if line:
                if self.on_message:
                    try:
                        self.on_message(line)
                    except Exception as ex:
                        print(f"[SERIAL CALLBACK ERROR] {ex}")
            else:
                time.sleep(0.02)

    def send_raw(self, msg: str):
        with self.lock:
            if not self.link or not self.link.is_open:
                self.connect()
            if not self.link or not self.link.is_open:
                print(f"[SERIAL MOCK] -> {msg.strip()}")
                return False
            try:
                self.link.write((msg.strip() + "\n").encode())
                return True
            except Exception as e:
                print(f"[SERIAL ERROR] {e}")
                self.close()
                return False

    def send_action(self, action: str):
        cmd = MOVE_COMMANDS.get(action.strip().upper().replace(" ", "_"))
        if cmd is not None:
            return self.send_raw(str(cmd))
        print(f"[SERIAL] Azione sconosciuta: {action}")
        return False

    def close(self):
        self._stop_reader.set()
        with self.lock:
            if self.link:
                try:
                    self.link.close()
                except Exception:
                    pass
                self.link = None
