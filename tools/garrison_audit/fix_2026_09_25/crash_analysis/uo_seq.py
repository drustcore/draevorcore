P = r"C:\Users\murdoc\AppData\Local\Temp\claude\c--Users-murdoc-Desktop-TrinityCore-6-2-3-20886-build-bin-Release\9bfb7eb8-a4eb-469b-a001-005cf77c1057\scratchpad\update_object_dump.log"
import sys
want = None; idx = 0; out = []
with open(P, "rb") as f:
    for line in f:
        if line.startswith(b"SMSG_UPDATE_OBJECT size="):
            want = int(line.split(b"=")[1].split()[0]); idx += 1
        elif want is not None:
            b = bytes.fromhex(line.decode(errors="ignore").strip()[:47])
            cnt = int.from_bytes(b[0:4], "little"); mp = int.from_bytes(b[4:6], "little")
            if cnt >= 80: out.append((idx, want, cnt, mp))
            want = None
for r in out: print(*r)
