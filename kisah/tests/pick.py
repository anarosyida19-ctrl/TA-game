import sys, replay
frames = replay.parse(sys.argv[1]); want = sys.argv[2]; out = sys.argv[3]; n = int(sys.argv[4]) if len(sys.argv) > 4 else 3
hits = [f for f in sorted(frames) if any(want in l for l in frames[f])]
print(len(hits), "frames mengandung", repr(want), hits[:3], hits[-3:])
step = max(1, len(hits) // n)
for f in hits[::step][:n]:
    replay.render(frames[f]).convert("RGB").save(f"{out}_{f}.png"); print("saved", f)
