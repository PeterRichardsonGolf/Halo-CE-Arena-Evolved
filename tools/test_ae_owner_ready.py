"""Tests of tools/ae_test/owner_ready.py: its ordered commands, failures, list ownership and dry run."""
import json
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE / "ae_test"))

import owner_ready  # noqa: E402


def arguments(tmp_path):
    tree = tmp_path / "tree"
    install = tmp_path / "latest"
    source = tree / "tools" / "ae_test" / "test_runs" / "one.txt"
    source.parent.mkdir(parents=True)
    source.write_text("list one\ntest a\ncheck Look\nmap bloodgulch\n")
    (install / "test-runs").mkdir(parents=True)
    return (["--box", "halo-build:ae-rc10-dedi", "--install", str(install), "--label", "ready",
             str(source), "--tree", str(tree)], tree, install, source)


def result(code=0, stdout="", stderr=""):
    return subprocess.CompletedProcess([], code, stdout, stderr)


def test_steps_run_in_order(tmp_path, monkeypatch, capsys):
    args, _tree, install, _source = arguments(tmp_path)
    (install / owner_ready.testenv.RECORD).write_text(json.dumps({"commit": "12345678"}))
    calls = []

    def fake_run(command, **kwargs):
        calls.append(command)
        if Path(command[1]).name == "deploy_latest.py":
            return result(stdout="deploy: OK\n")
        if Path(command[1]).name == "testenv.py":
            return result(stdout="GATE PASS\n")
        if command[0] == "ssh" and "preflight.py" in command[2]:
            return result(stdout="MEASURED PASS\nPREFLIGHT PASS one\n")
        return result()

    monkeypatch.setattr(owner_ready.subprocess, "run", fake_run)
    assert owner_ready.main(args) == 0
    assert [Path(command[1]).name if command[0] == sys.executable else command[1] if command[0] == "ssh"
            else command[0] for command in calls] == [
        "pgrep", "box_sync.py", "halo-build", "deploy_latest.py", "halo-build", "testenv.py"]
    output = capsys.readouterr().out
    assert "MEASURED PASS" in output
    assert output.rstrip().endswith("READY one on 12345678: LIST=one setsid nohup ./latest-testrun.sh")


def test_first_failed_step_stops_and_prints_its_tail(tmp_path, monkeypatch, capsys):
    args, _tree, _install, _source = arguments(tmp_path)
    calls = []

    def fake_run(command, **kwargs):
        calls.append(command)
        if Path(command[1]).name == "box_sync.py":
            return result(4, "\n".join(f"line {number}" for number in range(20)))
        return result()

    monkeypatch.setattr(owner_ready.subprocess, "run", fake_run)
    assert owner_ready.main(args) == 1
    assert len(calls) == 2
    output = capsys.readouterr().out
    assert "line 4\n" not in output and "line 5\n" in output and "line 19\n" in output
    assert output.rstrip().endswith("NOT READY: step 1 box sync: exit 4")


def test_differing_list_without_results_is_copied(tmp_path, monkeypatch):
    args, _tree, install, source = arguments(tmp_path)
    (install / owner_ready.testenv.RECORD).write_text(json.dumps({"commit": "abcdef01"}))
    (install / "test-runs" / "one.txt").write_text("old\n")

    def fake_run(command, **kwargs):
        if Path(command[1]).name == "deploy_latest.py":
            return result(stdout="deploy:   differs, left as it is (--force replaces it): one.txt\n")
        return result()

    monkeypatch.setattr(owner_ready.subprocess, "run", fake_run)
    assert owner_ready.main(args) == 0
    assert (install / "test-runs" / "one.txt").read_text() == source.read_text()


def test_differing_list_with_results_is_the_owners(tmp_path, monkeypatch, capsys):
    args, _tree, install, _source = arguments(tmp_path)
    deployed = install / "test-runs" / "one.txt"
    deployed.write_text("owner copy\n")
    (install / "test-runs" / "one.results.jsonl").write_text("{}\n")
    calls = []

    def fake_run(command, **kwargs):
        calls.append(command)
        if Path(command[1]).name == "deploy_latest.py":
            return result(stdout="deploy:   differs, left as it is (--force replaces it): one.txt\n")
        return result()

    monkeypatch.setattr(owner_ready.subprocess, "run", fake_run)
    assert owner_ready.main(args) == 1
    assert deployed.read_text() == "owner copy\n"
    assert len(calls) == 4
    assert capsys.readouterr().out.rstrip().endswith(
        "NOT READY: step 3 deploy: one differs and has results; the installed list is the owner's")


def test_dry_run_prints_commands_and_runs_nothing(tmp_path, monkeypatch, capsys):
    args, _tree, _install, _source = arguments(tmp_path)
    args.append("--dry-run")
    monkeypatch.setattr(owner_ready.subprocess, "run", lambda *a, **k: (_ for _ in ()).throw(AssertionError("ran")))
    assert owner_ready.main(args) == 0
    output = capsys.readouterr().out
    assert "box_sync.py" in output and "configure.py --release" in output
    assert "deploy_latest.py" in output and "preflight.py" in output and "testenv.py" in output
    assert output.rstrip().endswith("NOT READY: dry-run: commands only")
