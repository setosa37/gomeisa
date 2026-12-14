#!/usr/bin/env python3
import argparse
import json
import subprocess
import sys

with open("./makefile_preset.json", "r", encoding="utf-8") as f:
    arg_presets = json.load(f);

parser = argparse.ArgumentParser(description="Makefile helper script");
parser.add_argument("arch", choices=arg_presets.keys(), help="target architecture");
parser.add_argument("extra_args", nargs=argparse.REMAINDER, help="make arguments");
args = parser.parse_args();

preset = dict(arg_presets[args.arch]);

extra_args = [];
for arg in args.extra_args:
    if ("=" in arg):
        k, v = arg.split("=", 1);
        preset[k] = v;
    else:
        extra_args.append(arg);

make_cmd = ["make", *(f"{k}={v}" for k, v in preset.items()), *extra_args];
sys.exit(subprocess.run(make_cmd, check=False).returncode);
