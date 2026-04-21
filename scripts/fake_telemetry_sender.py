import json
import math
import socket
import time


UDP_IP = "127.0.0.1"
UDP_PORT = 45454


def main():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    t = 0.0

    while True:
        lat = 55.751244 + math.sin(t) * 0.035
        lon = 37.618423 + math.cos(t * 0.85) * 0.05
        alt = 120.0 + math.sin(t * 1.7) * 18.0
        speed = 15.0 + abs(math.cos(t * 1.2)) * 6.0

        payload = json.dumps({
            "lat": round(lat, 6),
            "lon": round(lon, 6),
            "alt": round(alt, 1),
            "speed": round(speed, 1),
        }).encode("utf-8")

        sock.sendto(payload, (UDP_IP, UDP_PORT))
        print(payload.decode("utf-8"))
        time.sleep(0.35)
        t += 0.16


if __name__ == "__main__":
    main()
