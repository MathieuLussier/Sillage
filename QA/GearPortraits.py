"""Compare two isolated ActOne solo tours, second run with -GearPortraits."""
from argparse import ArgumentParser
from pathlib import Path

from PIL import Image, ImageChops


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("empty", type=Path)
    parser.add_argument("equipped", type=Path)
    args = parser.parse_args()
    if args.empty.samefile(args.equipped):
        parser.error("Expected two different runs")
    for tour in (args.empty, args.equipped):
        log = (tour / "run.log").read_text(encoding="utf-8-sig")
        if log.count("PASS Portrait equipment slot") != 6 or "failed=0" not in log:
            parser.error(f"Missing equipment checks or unsuccessful run in {tour}")
    differences = []
    for hero in range(9):
        name = f"picker-{hero}.png"
        with Image.open(args.empty / name) as before, Image.open(args.equipped / name) as after:
            if before.size != after.size:
                parser.error("Run both tours with the same resolution")
            box = ImageChops.difference(before.convert("RGB"), after.convert("RGB")).getbbox()
            if box:
                differences.append((hero, box))
    if differences:
        parser.error(f"Inspect changed pixels (hero, bounding box) {differences}")
    print("PASS 9/9 full portraits identical in RGB")


if __name__ == "__main__":
    main()
