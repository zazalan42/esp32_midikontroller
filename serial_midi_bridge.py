#!/usr/bin/env python3
"""USB serial -> MIDI hid az ESP32 es a VCV Rack kozott.

Az ESP32-C3 nem tud igazi USB MIDI eszkoz lenni, ezert a MIDI byte-okat
a serial porton kuldi. Ez a program beolvassa oket es egy ALSA MIDI portot
csinal beloluk ("Virtual RawMIDI"), amit a VCV Rack-ben ki lehet valasztani.

Inditas:  ./serial_midi_bridge.py   (vagy: ./serial_midi_bridge.py /dev/ttyACM1)
"""
import ctypes
import os
import sys
import termios
import time

PORT = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyACM0"

# ALSA virtualis MIDI port (libasound, nem kell hozza semmit telepiteni)
asound = ctypes.CDLL("libasound.so.2")
midi_out = ctypes.c_void_p()
if asound.snd_rawmidi_open(None, ctypes.byref(midi_out), b"virtual", 0) < 0:
    raise SystemExit("Nem sikerult ALSA MIDI portot nyitni")


def send_midi(msg):
    buf = bytes(msg)
    asound.snd_rawmidi_write(midi_out, buf, len(buf))
    asound.snd_rawmidi_drain(midi_out)


def open_serial():
    fd = os.open(PORT, os.O_RDONLY | os.O_NOCTTY)
    attrs = termios.tcgetattr(fd)
    attrs[3] &= ~(termios.ICANON | termios.ECHO | termios.ISIG)  # nyers byte-ok
    attrs[0] &= ~(termios.ICRNL | termios.IXON)
    attrs[1] &= ~termios.OPOST
    attrs[6][termios.VMIN] = 1  # varjon legalabb 1 byte-ra
    attrs[6][termios.VTIME] = 0
    termios.tcsetattr(fd, termios.TCSANOW, attrs)
    return fd


def main():
    print("A VCV Rack-ben a MIDI eszkoz: 'Virtual RawMIDI' (ALSA)")
    while True:
        try:
            fd = open_serial()
        except OSError:
            print(f"Varok az ESP-re ({PORT}) ...")
            time.sleep(2)
            continue

        print(f"Csatlakozva: {PORT}")
        msg = []
        try:
            while True:
                data = os.read(fd, 64)
                if not data:
                    raise OSError("a port bezarult")
                for b in data:
                    if b & 0x80:  # status byte, uj uzenet kezdodik
                        msg = [b]
                    elif msg:  # adat byte
                        msg.append(b)
                        if len(msg) == 3:
                            send_midi(msg)
                            print("MIDI CC", msg[1], "=", msg[2])
                            msg = []
                    # a sima szoveg (pl. hibauzenetek) itt kimarad
        except OSError:
            print("Az ESP lecsatlakozott, ujra probalom...")
            os.close(fd)
            time.sleep(1)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
