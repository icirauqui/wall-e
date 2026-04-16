#!/usr/bin/env python3
import sys
import time
import select
import termios
import tty
import serial

BAUD = 9600
SEND_INTERVAL = 0.05   # 50 ms
KEY_HOLD_TIMEOUT = 0.12  # si no repite la tecla, asumimos que la soltaste

HELP = """
Controles:
  q -> motor izquierdo adelante
  a -> motor izquierdo atrás
  w -> motor derecho adelante
  s -> motor derecho atrás

Mantén pulsada la tecla para mover.
Al soltarla, el script deja de enviar y el Arduino parará solo.

Salir:
  ESC
"""

def main():
    if len(sys.argv) < 2:
        print(f"Uso: {sys.argv[0]} /dev/ttyUSB0")
        sys.exit(1)

    port = sys.argv[1]
    ser = serial.Serial(port, BAUD, timeout=0)

    fd = sys.stdin.fileno()
    old_settings = termios.tcgetattr(fd)
    tty.setcbreak(fd)

    # último instante en que vimos cada tecla
    last_seen = {
        'q': 0.0,
        'a': 0.0,
        'w': 0.0,
        's': 0.0,
    }

    last_send = {
        'q': 0.0,
        'a': 0.0,
        'w': 0.0,
        's': 0.0,
    }

    print(f"Conectado a {port} @ {BAUD}")
    print(HELP)

    try:
        while True:
            now = time.monotonic()

            # leer teclado sin bloquear
            rlist, _, _ = select.select([sys.stdin], [], [], 0.01)
            if rlist:
                ch = sys.stdin.read(1)

                if ch == '\x1b':  # ESC
                    print("\nSaliendo...")
                    break

                ch = ch.lower()
                if ch in last_seen:
                    last_seen[ch] = now

            # reenviar mientras consideremos la tecla "pulsada"
            for key in ('q', 'a', 'w', 's'):
                is_held = (now - last_seen[key]) <= KEY_HOLD_TIMEOUT
                should_send = (now - last_send[key]) >= SEND_INTERVAL

                if is_held and should_send:
                    ser.write(key.upper().encode('ascii'))
                    last_send[key] = now

    finally:
        termios.tcsetattr(fd, termios.TCSADRAIN, old_settings)
        ser.close()

if __name__ == "__main__":
    main()