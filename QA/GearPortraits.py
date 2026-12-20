"""Compare two isolated ActOne solo tours, second run with -GearPortraits."""
from argparse import ArgumentParser
from pathlib import Path

from PIL import Image, ImageChops


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("empty", type=Path)
    parser.add_argument("equipped", type=Path, nargs="?")
    parser.add_argument("--paired", action="store_true",
                        help="check full frames before and after changing the v27 outfit within one HeroTour")
    args = parser.parse_args()
    if args.paired:
        if args.equipped:
            parser.error("Pass one HeroTour directory for --paired")
        log = (args.empty / "run.log").read_text(encoding="utf-8-sig")
        if "failed=0" not in log or any(log.count(f"PASS Portrait with {word} outfit") != 9
                                        for word in ("empty", "complete")):
            parser.error("Missing v27 outfit checks")
    else:
        if args.equipped is None or args.empty.samefile(args.equipped):
            parser.error("Expected two different runs")
        for tour in (args.empty, args.equipped):
            log = (tour / "run.log").read_text(encoding="utf-8-sig")
            if log.count("PASS Portrait equipment slot") != 6 or "failed=0" not in log:
                parser.error(f"Missing equipment checks or unsuccessful run in {tour}")
    differences = []
    for hero in range(9):
        name = f"picker-{hero}.png"
        if args.paired:
            left, right = (args.empty / f"paired-{kit}-{hero}.png" for kit in ("empty", "full"))
        else:
            left, right = args.empty / name, args.equipped / name
        with Image.open(left) as before, Image.open(right) as after:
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
