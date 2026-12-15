
from pathlib import Path
import random
import shutil
import hashlib


ROOT = Path(__file__).resolve().parents[1]

SOURCE = ROOT / "data/raw/sudoku-exchange"
OUTPUT = ROOT / "data/catalog"

DIFFICULTIES = (
    "easy",
    "medium",
    "hard",
    "diabolical",
)

PUZZLES_PER_LEVEL = 1000
SEED = 42


def valid_puzzle(puzzle):
    if len(puzzle) != 81:
        return False

    if any(c not in "0123456789" for c in puzzle):
        return False

    if "0" not in puzzle or puzzle == "0" * 81:
        return False

    rows = [set() for _ in range(9)]
    cols = [set() for _ in range(9)]
    boxes = [set() for _ in range(9)]

    for index, digit in enumerate(puzzle):
        if digit == "0":
            continue

        row = index // 9
        col = index % 9
        box = (row // 3) * 3 + col // 3

        if (
            digit in rows[row]
            or digit in cols[col]
            or digit in boxes[box]
        ):
            return False

        rows[row].add(digit)
        cols[col].add(digit)
        boxes[box].add(digit)

    return True


def valid_id(puzzle_id, puzzle):
    expected_id = hashlib.sha1(
        puzzle.encode("ascii")
    ).hexdigest()[:12]

    return puzzle_id == expected_id


def main():
    rng = random.Random(SEED)

    seen_puzzles = set()
    seen_ids = set()

    catalog = {}

    for difficulty in DIFFICULTIES:
        path = SOURCE / f"{difficulty}.txt"

        records = path.read_text(
            encoding="ascii"
        ).splitlines()

        rng.shuffle(records)

        selected = []
        rejected = 0

        for record in records:
            fields = record.split()

            if len(fields) != 3:
                rejected += 1
                continue

            puzzle_id, puzzle, _ = fields

            if (
                not valid_puzzle(puzzle)
                or not valid_id(puzzle_id, puzzle)
                or puzzle in seen_puzzles
            ):
                rejected += 1
                continue

            if puzzle_id in seen_ids:
                raise RuntimeError(
                    f"Hash collision detected: {puzzle_id}"
                )

            selected.append(f"{puzzle_id} {puzzle}")

            seen_puzzles.add(puzzle)
            seen_ids.add(puzzle_id)

            if len(selected) == PUZZLES_PER_LEVEL:
                break

        if len(selected) != PUZZLES_PER_LEVEL:
            raise RuntimeError(
                f"Not enough valid puzzles: {difficulty}"
            )

        catalog[difficulty] = selected

        print(
            f"{difficulty:12} | "
            f"Selected: {len(selected):4} | "
            f"Rejected: {rejected}"
        )

    OUTPUT.mkdir(parents=True, exist_ok=True)

    for difficulty, records in catalog.items():
        path = OUTPUT / f"{difficulty}.txt"

        path.write_text(
            "\n".join(records) + "\n",
            encoding="ascii",
            newline="\n",
        )

    shutil.copyfile(
        SOURCE / "LICENSE.txt",
        OUTPUT / "LICENSE.txt",
    )

    print(f"\nTotal puzzles: {len(seen_puzzles)}")
    print(f"Unique IDs: {len(seen_ids)}")
    print(f"Catalog: {OUTPUT}")
    print("SUCCESS")


if __name__ == "__main__":
    main()
