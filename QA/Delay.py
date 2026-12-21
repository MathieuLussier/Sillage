"""Repeatable loopback delay, jitter, datagram loss and duplicates for one QA peer."""
import heapq, os, random, re, select, socket, time
from pathlib import Path
folder = Path(os.environ.get("SILLAGE_QA_BENCH", Path(os.environ["LOCALAPPDATA"]) / "Sillage/Saved/BancEssai"))
source = (folder / "Room.txt").read_text(encoding="utf-8-sig").strip()
room = re.fullmatch(r"127\.0\.0\.1:(\d+)/([a-fA-F0-9]{32})", source)
assert room
host = ("127.0.0.1", int(room[1]))
peer = None
pending = []
rng = random.Random(150)
received = lost = duplicated = 0
with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
    sock.bind(("127.0.0.1", 0))
    (folder / "DelayRoom.txt").write_text(f"127.0.0.1:{sock.getsockname()[1]}/{room[2]}",encoding="ascii")
    start = last = time.monotonic()
    limit = min(6600, max(125, int(os.environ.get("SILLAGE_QA_DELAY_LIMIT", "125"))))
    # With several editor peers the first frame may follow mesh and shader
    # initialization by over 20 s. Disconnection timing starts on first contact.
    opening = 115 if limit > 125 else 13
    while time.monotonic()-start < limit and time.monotonic()-last < (13 if peer else opening):
        now = time.monotonic()
        while pending and pending[0][0] <= now:
            _, target, payload = heapq.heappop(pending)
            sock.sendto(payload, target)
        wait = min(.02,max(0,pending[0][0]-now)) if pending else .02
        if not select.select([sock],[],[],wait)[0]:
            continue
        try:
            payload, addr = sock.recvfrom(1400)
        except ConnectionResetError:
            # Windows reports ICMP unreachable while the guest socket is closed.
            continue
        if addr[0] != "127.0.0.1":
            continue
        last = time.monotonic()
        if addr != host:
            peer = addr
        target = peer if addr == host else host
        if not target:
            continue
        received += 1
        if rng.random() < .03:
            lost += 1
        else:
            heapq.heappush(pending,(last + rng.uniform(.035,.075),target,payload))
            if rng.random() < .01:
                duplicated += 1
                heapq.heappush(pending,(last + .09,target,payload))
print(f"UDP packets={received} lost={lost} duplicated={duplicated}")
