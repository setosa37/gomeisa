#!/usr/bin/env python3
from pathlib import Path
import argparse
import tomllib
import subprocess
import sys


local_dir = Path(__file__).resolve().parent;
makefile_dir = local_dir.parent;

def check_environment(arch: str, preset: dict, targets: list) -> None:
    check_target = [];
    cross_compile = preset.get("CROSS_COMPILE", "");
    cc      = cross_compile + "gcc";
    cpp     = cross_compile + "cpp";
    ld      = cross_compile + "ld";
    objcopy = cross_compile + "objcopy";
    objdump = cross_compile + "objdump";
    size    = cross_compile + "size";
    qemu    = preset.get("QEMU", f"qemu-system-{arch}");

    if   ("disasm" in targets): check_target.append((objdump, "--version"));
    elif ("run"    in targets): check_target.append((qemu,    "-version"));
    elif ("size"   in targets): check_target.append((size,    "--version"));
    elif ("clean"  in targets): pass;
    else:
        check_target.append((cc, "--version"));
        check_target.append((cpp, "--version"));
        check_target.append((ld, "--version"));
        check_target.append((objcopy, "--version"));
    
    for tool, flag in check_target:
        check_res = False;
        try:
            res = subprocess.run([tool, flag], capture_output=True, text=True, check=False);
            check_res = res.returncode == 0;
        except FileNotFoundError:
            check_res = False;
        if (not check_res):
            print(f"\033[31m\"{tool}\" is missing or broken!\033[0m", file=sys.stderr);
            try:
                ans = input("Continue anyway? [y/N]: ").strip().lower();
            except (EOFError, KeyboardInterrupt):
                print("\nAborted.", file=sys.stderr);
                sys.exit(1);
            if (ans not in ("y", "yes")):
                print("\nAborted.", file=sys.stderr);
                sys.exit(1);
        else:
            print(f"\"{tool}\" is ready.");

def main() -> None:
    with open(local_dir/"makefile_preset.toml", "rb") as f:
        arg_presets = tomllib.load(f);
    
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

    check_environment(args.arch, preset, extra_args);
    
    make_cmd = ["make", *(f"{k}={v}" for k, v in preset.items()), *extra_args];
    sys.exit(subprocess.run(make_cmd, cwd=makefile_dir, check=False).returncode);

if (__name__ == "__main__"):
    main();
