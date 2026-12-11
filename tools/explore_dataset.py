from pathlib import Path
from urllib.request import urlretrieve

import pandas as pd
import pyarrow.parquet as pq


ROOT = Path(__file__).resolve().parents[1]

RAW_DIR = ROOT / "data" / "raw"
DATASET = RAW_DIR / "valid_0.parquet"

URL = (
    "https://huggingface.co/datasets/"
    "Ritvik19/Sudoku-Dataset/resolve/main/"
    "valid_0.parquet"
)


def download_dataset():
    RAW_DIR.mkdir(parents=True, exist_ok=True)

    if DATASET.exists():
        print(f"Dataset already exists: {DATASET}")
        return

    temporary = DATASET.with_suffix(".parquet.part")

    print("Downloading dataset...")

    urlretrieve(URL, temporary)
    temporary.replace(DATASET)

    print(f"Downloaded: {DATASET}")


def explore_dataset():
    parquet = pq.ParquetFile(DATASET)

    print("\n=== PARQUET METADATA ===\n")

    print(f"Rows: {parquet.metadata.num_rows:,}")
    print(f"Columns: {parquet.metadata.num_columns}")
    print(f"Row groups: {parquet.num_row_groups}")
    print(f"File size: {DATASET.stat().st_size / 1e6:.2f} MB")

    print("\n=== SCHEMA ===\n")
    print(parquet.schema_arrow)

    df = pd.read_parquet(DATASET)

    print("\n=== FIRST FIVE ROWS ===\n")
    print(df.head().to_string(index=False))

    print("\n=== DATA TYPES ===\n")
    print(df.dtypes)

    print("\n=== MISSING VALUES ===\n")
    print(df.isna().sum())

    print("\n=== DUPLICATES ===\n")
    print(f"Duplicated rows: {df.duplicated().sum():,}")

    if "puzzle" in df.columns:
        print(
            f"Duplicated puzzles: "
            f"{df['puzzle'].duplicated().sum():,}"
        )

    print("\n=== NUMERICAL STATISTICS ===\n")

    numerical = df.select_dtypes(include="number")

    if not numerical.empty:
        print(numerical.describe().to_string())

    for column in ("missing", "difficulty", "set", "source"):
        if column in df.columns:
            print(f"\n=== DISTRIBUTION: {column} ===\n")
            print(
                df[column]
                .value_counts(dropna=False)
                .sort_index()
                .to_string()
            )

    if "puzzle" in df.columns:
        print("\n=== PUZZLE LENGTHS ===\n")
        print(df["puzzle"].str.len().value_counts())

        print("\n=== ACTUAL EMPTY CELL COUNTS ===\n")

        actual_missing = df["puzzle"].str.count("0")

        print(actual_missing.describe())

        if "missing" in df.columns:
            mismatches = (
                actual_missing != df["missing"]
            ).sum()

            print(
                f"Missing-count mismatches: {mismatches:,}"
            )

    if "solution" in df.columns:
        print("\n=== SOLUTION LENGTHS ===\n")
        print(df["solution"].str.len().value_counts())

    print("\n=== MEMORY USAGE ===\n")

    memory = df.memory_usage(deep=True).sum()

    print(f"DataFrame memory: {memory / 1e6:.2f} MB")


if __name__ == "__main__":
    download_dataset()
    explore_dataset()
