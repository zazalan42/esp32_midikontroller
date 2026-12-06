#!/usr/bin/env python3
"""USB serial -> MIDI hid az ESP32 es a VCV Rack kozott.

Az ESP32-C3 nem tud igazi USB MIDI eszkoz lenni, ezert a MIDI byte-okat
a serial porton kuldi. Ez a program beolvassa oket es egy ALSA MIDI portot
csinal beloluk ("ESP32 Kontroller"), amit a VCV Rack-ben ki lehet valasztani.

Fix nevvel jelenik meg, de az ALSA szama (pl. 128) attol fugg, ki indult
elobb. Ezert ezt a VCV Rack ELOTT kell inditani (legjobb automatikusan
bejelentkezeskor, lasd README), igy a VCV mindig ugyanazt a portot talalja.

Inditas:  ./serial_midi_bridge.py   (vagy: ./serial_midi_bridge.py /dev/ttyACM1)
"""
import ctypes
import os
import sys
import termios
import time

PORT = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyACM0"

CLIENT_NAME = b"ESP32 Kontroller"

# ALSA sequencer MIDI port (libasound, nem kell hozza semmit telepiteni)
asound = ctypes.CDLL("libasound.so.2")
seq = ctypes.c_void_p()
if asound.snd_seq_open(ctypes.byref(seq), b"default", 1, 0) < 0:  # 1 = csak kimenet
    raise SystemExit("Nem sikerult ALSA MIDI portot nyitni")
asound.snd_seq_set_client_name(seq, CLIENT_NAME)
# olvashato + feliratkozhato port, MIDI eszkoz + alkalmazas tipus
seq_port = asound.snd_seq_create_simple_port(seq, b"MIDI", 1 | 32, 2 | (1 << 20))
if seq_port < 0:
    raise SystemExit("Nem sikerult ALSA MIDI portot letrehozni")

# MIDI byte -> ALSA esemeny atalakito
encoder = ctypes.c_void_p()
asound.snd_midi_event_new(16, ctypes.byref(encoder))


def send_midi(msg):
    # snd_seq_event_t: 28 byte, a mezok helye: queue=3, source=12, dest=14
    ev = ctypes.create_string_buffer(32)
    asound.snd_midi_event_reset_encode(encoder)
    if asound.snd_midi_event_encode(encoder, bytes(msg), len(msg), ev) <= 0:
        return
    ev[3] = 253           # SND_SEQ_QUEUE_DIRECT: azonnal
    ev[13] = seq_port     # forras port
    ev[14] = 254          # SND_SEQ_ADDRESS_SUBSCRIBERS: mindenkinek aki figyel
    ev[15] = 253          # SND_SEQ_ADDRESS_UNKNOWN
    asound.snd_seq_event_output_direct(seq, ev)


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
    print("A VCV Rack-ben a MIDI eszkoz: 'ESP32 Kontroller' (ALSA)")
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
