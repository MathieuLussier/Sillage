"""Archive a completed Windows suite, its performance counters and the C++ survey."""
import csv
import subprocess
import hashlib
import statistics
from pathlib import Path
import sys

root = Path(__file__).resolve().parents[1]
subprocess.run([sys.executable, str(root / "QA/Locale.py")], check=True)
build = root / (sys.argv[1] if len(sys.argv)>1 else "Livraison/Windows")
local = root / "Local"
config = (root / "Config/DefaultGame.ini").read_text(encoding="utf-8-sig")
version = next(line.split("=", 1)[1].strip() for line in config.splitlines() if line.startswith("ProjectVersion="))
if not all(part.isdecimal() for part in version.split(".")):
    raise ValueError("Invalid project version")
out = root / "QA/Results" / version
out.mkdir(parents=True, exist_ok=True)
if not (build / "Sillage.exe").is_file():
    raise FileNotFoundError("Missing Windows launcher")
binary = build / "Sillage/Binaries/Win64/Sillage-Win64-Shipping.exe"
tests = "Verify Load Recovery Keys Powers Waves Silence Cursor Legends Tour Display FullHD QHD UHD Marathon PendingSave PendingLoad".split()
records = {}

def recent(path, threshold):
    if path.stat().st_mtime < threshold:
        raise RuntimeError(f"Older than the build or test run: {path}")
    return path.read_text(encoding="utf-8-sig")

for test in tests:
    data = recent(local / f"Windows-{test}.log",binary.stat().st_mtime)
    if "failed=0" not in data or "FAIL " in data or "meshes=117/117" not in data or "audio=35" not in data:
        raise RuntimeError(test)
    records[test + ".txt"] = data

if records["Powers.txt"].count("PASS cast without dodge, power struck") != 9 or records["Powers.txt"].count("PASS repeat during cooldown rejected") != 9:
    raise RuntimeError("Incomplete power test")
if "PASS next roster" not in records["Waves.txt"] or "PASS saved language and roster" not in records["PendingLoad.txt"]:
    raise RuntimeError("Incomplete language or wave test")
if "PASS natural silence active" not in records["Silence.txt"] or "PASS fire resumed and end cue" not in records["Silence.txt"]:
    raise RuntimeError("Incomplete Silence test")
if not all(check in records["Cursor.txt"] for check in (
    "CURSOR 3840x2160", "PASS cursor reaches viewport edge", "PASS 4K cursor pixels in six captures"
)):
    raise RuntimeError("Incomplete 4K cursor test")
if not all("PASS "+check in records["Legends.txt"] for check in (
    "branch learned","restored progression and draft","bestiary creature","tab resumes","guardian signature"
)):
    raise RuntimeError("Incomplete Legends test")
if "PASS v4 pending draft and power migrated" not in records["Display.txt"] or "PASS saved talents equipment bestiary path" not in records["PendingLoad.txt"]:
    raise RuntimeError("Incomplete progression migration or persistence check")
if "PASS returned after resizes" not in records["Display.txt"] or "BENCH 3840x2160" not in records["UHD.txt"]:
    raise RuntimeError("Missing display or UHD check")

for filename in ("normal.txt","stress.txt"):
    records[filename] = recent(local / "SimCpp" / filename,max((root / "Source/Sillage" / f).stat().st_mtime for f in ("Flight.cpp","Flight.h","Powers.inl","Progression.inl","Chronicle.inl")))

for test in ("FullHD","QHD","UHD","Marathon"):
    path = local / f"Counters-{test}.csv"
    data = recent(path,(local / "Windows-Verify.log").stat().st_mtime)
    samples = [{k:float(v.replace(",", ".")) for k,v in row.items()} for row in csv.DictReader(data.splitlines())]
    live = [s for s in samples if 3<=s["elapsed"]<=13]
    if len(live)<15 or not max(s["gpu3DPct"] for s in live):
        raise RuntimeError(f"Not enough GPU samples in {test}")
    print(test,len(live), "samples, seconds 3-13")
    for key in ("cpuCores","gpu3DPct","vramMiB","rssMiB"):
        col=[s[key] for s in live]
        print(key,"mean",round(statistics.mean(col),2),"peak",max(col))
    records[path.name] = data

sums = []
for f in sorted(build.rglob("*")):
    if f.is_file() and "Saved" not in f.parts:
        with f.open("rb") as stream:
            sha = hashlib.file_digest(stream,"sha256").hexdigest()
        sums.append(f"{sha}  {f.relative_to(build).as_posix()}")
records["SHA256.txt"] = "\n".join(sums)+"\n"
for name,content in records.items():
    (out/name).write_text(content,encoding="utf-8",newline="\n")
print("Archived",len(records),"results,",len(sums),"build files")
