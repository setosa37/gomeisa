#!/usr/bin/env python3
from pathlib import Path
import argparse
import subprocess

grep_path = Path(__file__).resolve().parent.parent;
exclude_dir = ["build", "docs", "tool"];

def grep(target: str, raw: bool) -> None:
    exclude_args = ["--exclude-dir="+d for d in exclude_dir];
    grep_flag = "-rn";
    if (raw): grep_flag += "F";
    res = subprocess.run\
    (
        ["grep", grep_flag, *exclude_args, target],
        cwd=grep_path,
        capture_output=True,
        text=True,
        check=False
    );
    return res.stdout.split("\n");

def main() -> None:
    parser = argparse.ArgumentParser(description="grep in gomeisa source");
    parser.add_argument("-F", "--fixed-strings", action="store_true", help="fixed string");
    parser.add_argument("extra_args", nargs=argparse.REMAINDER, help="pattern to find");
    args = parser.parse_args();

    to_find = args.extra_args;
    for pattern in to_find:
        res = grep(pattern, args.fixed_strings);
        print(f"\"{pattern}\" Result :");
        print("\n".join(res));

if __name__ == "__main__":
    main();
