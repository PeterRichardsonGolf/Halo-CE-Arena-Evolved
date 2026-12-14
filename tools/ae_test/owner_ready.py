#!/usr/bin/env python3
"""Prepare a build and its TEST RUN lists for the owner, then prove that the launch gate passes.

    python3 tools/ae_test/owner_ready.py --box <host>:<folder> --install <AE Latest folder> --label <label>
        <list files...> [--tree .] [--no-build] [--dry-run]

It syncs the tree to the build box, configures and builds it, deploys it with its test tools and lists, runs each
list's owner preflight on the box, and runs the same gate the launch script runs. A differing installed list is
replaced only when it has no results; a list with results belongs to the owner and stops the preparation.
"""
import argparse
import shlex
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import testenv  # noqa: E402


def command_text(command):
    """A command as it is printed before it runs."""
    return shlex.join(str(word) for word in command)


def remote_path(path):
    """Quote a path for the remote shell while leaving its leading ~/ to expand there."""
    text = str(path)
    if text.startswith("~/"):
        return "~/" + shlex.quote(text[2:])
    return shlex.quote(text)


def run(command, dry_run=False):
    """Print and run a command, returning its exit code and combined output."""
    print(f"$ {command_text(command)}")
    if dry_run:
        return 0, ""
    done = subprocess.run(command, capture_output=True, text=True)
    return done.returncode, "\n".join(part.rstrip("\n") for part in (done.stdout, done.stderr) if part)


def not_ready(step, reason, output=""):
    """Print the tail of a failed step and its final NOT READY line."""
    lines = output.splitlines()
    if lines:
        print(f"{step} output (last {min(15, len(lines))} lines):")
        for line in lines[-15:]:
            print(line)
    print(f"NOT READY: {step}: {reason}")
    return 1


def differing_lists(output):
    """The names deploy_latest.py says differ in the install."""
    names = []
    for line in output.splitlines():
        marker = "differs, left as it is (--force replaces it): "
        if marker in line:
            names.append(line.split(marker, 1)[1].strip())
    return names


def copy_differing_lists(install, lists, deploy_output):
    """Replace requested differing lists without results; return an owner's list name when one must be left alone."""
    differing = set(differing_lists(deploy_output))
    for source in lists:
        if source.name not in differing:
            continue
        list_id = source.stem
        results = install / "test-runs" / f"{list_id}.results.jsonl"
        if results.exists():
            return list_id
        target = install / "test-runs" / source.name
        target.write_text(testenv.deployed_text(source.read_text(encoding="utf-8")), encoding="utf-8")
        print(f"list {list_id}: copied the tree's version (no results file)")
    return ""


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--box", required=True, help="host:folder synced and built by the command")
    parser.add_argument("--install", required=True, type=Path, help="the AE Latest folder")
    parser.add_argument("--label", required=True)
    parser.add_argument("lists", nargs="+", type=Path)
    parser.add_argument("--tree", type=Path, default=Path("."))
    parser.add_argument("--maps", default="~/halo-data/maps")
    parser.add_argument("--root", default="~/ae-work/preflight-owner")
    parser.add_argument("--no-build", action="store_true")
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args(argv)
    if ":" not in args.box:
        parser.error("--box is host:folder")
    host, folder = args.box.split(":", 1)
    tree = args.tree.resolve()
    install = args.install.expanduser().resolve()
    lists = [(path if path.is_absolute() else tree / path).resolve() for path in args.lists]
    try:
        relative_lists = [path.relative_to(tree) for path in lists]
    except ValueError:
        parser.error("every list file must be in --tree")
    ids = [path.stem for path in lists]

    running_code, running_output = run(["pgrep", "-a", "-x", testenv.PROGRAM], args.dry_run)
    if running_code not in (0, 1):
        return not_ready("step 0", f"pgrep exited {running_code}", running_output)
    players = [line for line in running_output.splitlines() if "--server" not in line.split()]
    if players:
        return not_ready("step 0", "a game runs from the install", "\n".join(players))

    sync = [sys.executable, str(HERE / "box_sync.py"), args.box, "--tree", str(tree),
            "--owner", f"owner_ready {args.label}"]
    code, output = run(sync, args.dry_run)
    if code:
        return not_ready("step 1 box sync", f"exit {code}", output)

    if not args.no_build:
        build_line = (f"cd {remote_path(folder)} && python configure.py --release && "
                      "nice ninja -j8 linux64")
        code, output = run(["ssh", host, build_line], args.dry_run)
        if code:
            return not_ready("step 2 build", f"exit {code}", output)

    deploy = [sys.executable, str(HERE / "deploy_latest.py"), "--from", args.box, "--to", str(install),
              "--label", args.label, "--lists", "--go"]
    code, output = run(deploy, args.dry_run)
    if code:
        return not_ready("step 3 deploy", f"exit {code}", output)
    if not args.dry_run:
        owner_list = copy_differing_lists(install, lists, output)
        if owner_list:
            return not_ready("step 3 deploy",
                             f"{owner_list} differs and has results; the installed list is the owner's")

    for relative, list_id in zip(relative_lists, ids):
        preflight_line = (f"cd {remote_path(folder)} && python3 tools/ae_test/preflight.py --owner --beside --wait 0 "
                          f"{remote_path(relative)} --game build/linux64/halo --maps {remote_path(args.maps)} "
                          f"--root {remote_path(args.root)}")
        code, output = run(["ssh", host, preflight_line], args.dry_run)
        for line in output.splitlines():
            if any(word in line for word in ("MEASURE", "PREFLIGHT", "PROXY", "FRAME")):
                print(line)
        if code:
            return not_ready(f"step 4 preflight {list_id}", f"exit {code}", output)

    preflight = f"{host}:{args.root}"
    for list_id in ids:
        gate = [sys.executable, str(install / "testenv-tree" / "tools" / "ae_test" / "testenv.py"),
                "check", str(install), list_id, "--preflight", preflight]
        code, output = run(gate, args.dry_run)
        if code:
            return not_ready(f"step 5 gate {list_id}", f"exit {code}", output)

    if args.dry_run:
        print("NOT READY: dry-run: commands only")
        return 0
    record = testenv.read_record(install) or {}
    commit = str(record.get("commit", "unknown"))[:8]
    joined = " ".join(ids)
    print(f"READY {joined} on {commit}: LIST={ids[0]} setsid nohup ./latest-testrun.sh")
    return 0


if __name__ == "__main__":
    sys.exit(main())
