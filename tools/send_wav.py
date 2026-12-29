"""Stream a 16 kHz mono PCM WAV to SerialPCM or WakeWord."""
import argparse
import time
import wave

import serial


def send(port, source):
    if (source.getframerate(), source.getsampwidth(), source.getnchannels()) != (16000, 2, 1):
        raise ValueError("Expected a 16 kHz 16-bit mono WAV")
    tail = 100
    while True:
        block = source.readframes(160)
        if not block:
            if not tail:
                return
            tail -= 1
        port.write(block.ljust(320, bytes(1)))
        deadline = time.monotonic() + 5
        while time.monotonic() < deadline:
            line = port.readline().decode("utf-8", "replace").strip()
            if line == "OK":
                break
            if line:
                print(line)
        else:
            raise TimeoutError("No OK from board. Check port, USB CDC and sketch.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port")
    parser.add_argument("wav")
    args = parser.parse_args()
    with wave.open(args.wav, "rb") as source:
        with serial.Serial(args.port, 115200, timeout=1, write_timeout=3) as port:
            time.sleep(2)
            port.reset_input_buffer()
            send(port, source)
