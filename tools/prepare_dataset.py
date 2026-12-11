from pathlib import Path
import argparse

import numpy as np
import pandas as pd


ROOT = Path(__file__).resolve().parents[1]

DATASET = ROOT / "data" / "raw" / "valid_0.parquet"

OUTPUT_DIR = ROOT / "data" / "processed"
OUTPUT_FILE = OUTPUT_DIR / "solver_test.csv"

DIGITS = np.arange(1, 10, dtype=np.uint8)

SEED = 42


def parse_arguments():
    parser = argparse.ArgumentParser(
        description="Prepare Sudoku solver test dataset"
    )

    parser.add_argument(
        "--samples",
        type=int,
        default=100,
        help="Number of puzzles to export"
    )

    args = parser.parse_args()

    if args.samples <= 0:
        parser.error("--samples must be positive")

    return args


def strings_to_arrays(series):
    joined = "".join(series.tolist())

    return (
        np.frombuffer(
            joined.encode("ascii"),
            dtype=np.uint8
        ) - ord("0")
    ).reshape(-1, 9, 9)


def validate_solutions(puzzles, solutions):
    # Every original clue must be preserved.
    clues_valid = np.all(
        (puzzles == 0) | (puzzles == solutions),
        axis=(1, 2)
    )

    # Every row must contain digits 1 through 9.
    rows_valid = np.all(
        np.sort(solutions, axis=2) == DIGITS,
        axis=(1, 2)
    )

    # Every column must contain digits 1 through 9.
    columns = solutions.transpose(0, 2, 1)

    columns_valid = np.all(
        np.sort(columns, axis=2) == DIGITS,
        axis=(1, 2)
    )

    # Transform the nine 3x3 boxes into nine rows.
    blocks = (
        solutions
        .reshape(-1, 3, 3, 3, 3)
        .transpose(0, 1, 3, 2, 4)
        .reshape(-1, 9, 9)
    )

    blocks_valid = np.all(
        np.sort(blocks, axis=2) == DIGITS,
        axis=(1, 2)
    )

    print("\n=== SOLUTION VALIDATION ===\n")

    print(f"Invalid clues: {(~clues_valid).sum():,}")
    print(f"Invalid rows: {(~rows_valid).sum():,}")
    print(f"Invalid columns: {(~columns_valid).sum():,}")
    print(f"Invalid blocks: {(~blocks_valid).sum():,}")

    return (
        clues_valid
        & rows_valid
        & columns_valid
        & blocks_valid
    )


def select_sample(df, sample_size):
    df = df.copy()

    sample_size = min(sample_size, len(df))

    df["missing_group"] = pd.cut(
        df["missing"],
        bins=[-1, 20, 30, 40, 50, 60, 81],
        labels=[
            "0-20",
            "21-30",
            "31-40",
            "41-50",
            "51-60",
            "61-81"
        ]
    )

    groups = list(
        df.groupby("missing_group", observed=True)
    )

    if not groups:
        raise ValueError("No valid puzzles available")

    samples_per_group = sample_size // len(groups)

    selected = []

    for group_name, group in groups:
        count = min(samples_per_group, len(group))

        selected.append(
            group.sample(
                n=count,
                random_state=SEED
            )
        )

    sample = pd.concat(selected)

    remaining_count = sample_size - len(sample)

    if remaining_count > 0:
        remaining = df.drop(index=sample.index)

        extra = remaining.sample(
            n=remaining_count,
            random_state=SEED
        )

        sample = pd.concat([sample, extra])

    return sample.sample(
        frac=1,
        random_state=SEED
    ).reset_index(drop=True)


def prepare_dataset(sample_size):
    if not DATASET.exists():
        raise FileNotFoundError(
            "Dataset not found. Run explore_dataset.py first."
        )

    df = pd.read_parquet(DATASET)

    required = {"puzzle", "solution"}

    if not required.issubset(df.columns):
        raise ValueError(
            f"Required columns missing: "
            f"{required - set(df.columns)}"
        )

    original_count = len(df)

    print("\n=== DATASET PREPARATION ===\n")
    print(f"Original puzzles: {original_count:,}")

    valid_format = (
        df["puzzle"].str.fullmatch(r"[0-9]{81}", na=False)
        & df["solution"].str.fullmatch(r"[1-9]{81}", na=False)
    )

    df = df.loc[valid_format].copy()

    print(f"Valid string format: {len(df):,}")

    puzzles = strings_to_arrays(df["puzzle"])
    solutions = strings_to_arrays(df["solution"])

    valid_solutions = validate_solutions(
        puzzles,
        solutions
    )

    df = df.loc[valid_solutions].copy()

    print(f"\nValid puzzle-solution pairs: {len(df):,}")

    df = df.drop_duplicates(subset="puzzle")
    df = df.reset_index(drop=True)

    print(f"Unique puzzle strings: {len(df):,}")

    if df.empty:
        raise ValueError("No valid puzzles found")

    # Recalculate empty cells instead of trusting metadata.
    df["missing"] = df["puzzle"].str.count("0")

    sample = select_sample(df, sample_size)

    columns = [
        "puzzle",
        "solution",
        "missing"
    ]

    OUTPUT_DIR.mkdir(
        parents=True,
        exist_ok=True
    )

    sample[columns].to_csv(
        OUTPUT_FILE,
        index=False
    )

    print("\n=== EXPORTED SAMPLE ===\n")

    print(f"Exported puzzles: {len(sample):,}")
    print(f"Output: {OUTPUT_FILE}")
    print(f"Random seed: {SEED}")

    print("\n=== SAMPLE DISTRIBUTION ===\n")

    print(
        sample["missing_group"]
        .value_counts()
        .sort_index()
    )

    print("\n=== EMPTY CELL STATISTICS ===\n")

    print(sample["missing"].describe())


if __name__ == "__main__":
    args = parse_arguments()
    prepare_dataset(args.samples)
