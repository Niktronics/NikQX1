import queue
import threading

from ai import Ai
from vision import Vision
from robot_serial import RobotSerial

robotSerial = RobotSerial()

smartMode = True

smart_queue = queue.Queue()
smart_stop = threading.Event()
smart_threads = []


def handle_serial_message(line: str):
    global smartMode
    
    cmd = line.strip().upper()
    if cmd == "SMART_ON":
        if not smartMode:
            smartMode = True
            start_smart_mode()
            print("[SMART_MODE] ATTIVATA da seriale")
        else:
            print("[SMART_MODE] Già attiva")
    elif cmd == "SMART_OFF":
        if smartMode:
            smartMode = False
            stop_smart_mode()
            print("[SMART_MODE] DISATTIVATA da seriale")
        else:
            print("[SMART_MODE] Già disattivata")


def perform(actions: list[str]) -> dict:
    for act in actions:
        print(f"[ACTION] {act}")
        robotSerial.send_action(act)
    return {"status": "ok"}


def handle_message(msg):
    src, mtype, data = msg.get("source"), msg.get("type"), msg.get("data")
    if src == "ai":
        if mtype == "user_transcription":
            print(f"TU: {data}")
        elif mtype == "ai_transcription":
            print(f"AIKO: {data}")
        elif mtype == "error":
            print(f"[AI ERROR] {data}")
    elif src == "vision" and mtype == "obstacles":
        for zone, info in data.items():
            if info.get("status") == "PERICOLO":
                print(f"[OSTACOLO] {zone}: {info.get('distance', 0):.2f}m -> STOP")
                robotSerial.send_action("FORCE_STOP")
                break


def start_smart_mode():
    global smart_threads
    
    smart_stop.clear()
    while not smart_queue.empty():
        try:
            smart_queue.get_nowait()
        except queue.Empty:
            break
    
    vision = Vision(out_queue=smart_queue, stop_event=smart_stop)
    ai = Ai(out_queue=smart_queue, stop_event=smart_stop, tools=[perform], tool_handlers={"perform": perform})
    
    t_vision = threading.Thread(target=vision.run, daemon=True)
    t_ai = threading.Thread(target=ai.run, daemon=True)
    
    t_vision.start()
    t_ai.start()
    smart_threads = [t_vision, t_ai]


def stop_smart_mode():
    smart_stop.set()
    for t in smart_threads:
        t.join(timeout=1.0)
    smart_threads.clear()


def main():
    print("[NikQX1] Avvio...")
    
    robotSerial.on_message = handle_serial_message
    robotSerial.connect()
    
    if smartMode:
        print("[SMART_MODE] Avvio immediato")
        start_smart_mode()
    else:
        print("[SMART_MODE] In attesa...")
    
    try:
        while True:
            if smartMode:
                try:
                    handle_message(smart_queue.get(timeout=0.1))
                except queue.Empty:
                    pass
            else:
                smart_stop.wait(0.1)
                
    except KeyboardInterrupt:
        print("\n[NikQX1] Arresto...")
    finally:
        if smartMode:
            stop_smart_mode()
        robotSerial.close()
        print("[NikQX1] Chiuso.")


if __name__ == "__main__":
    main()