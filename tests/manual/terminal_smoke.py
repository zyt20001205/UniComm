"""Run on Windows with the Qt SDK on PATH:

python tests/manual/terminal_smoke.py <UniComm.exe> <workspace-with-a-saved-terminal>

Only the dock layout is read from the supplied workspace. The test restores it
in a temporary workspace and checks that a terminal page can launch cmd.exe.
"""

import argparse
import base64
import json
import os
from pathlib import Path
import subprocess
import tempfile
import time


def run(executable, saved_workspace):
    saved = json.loads((saved_workspace / ".unicomm/config.json").read_bytes())
    layout = json.loads(base64.b64decode(saved["mainConfig"]["state"]))
    frames = layout["mainWindows"][0]["multiSplitterLayout"]["frames"].values()
    terminals = [name for frame in frames for name in frame["dockWidgets"]
                 if name.startswith("terminal:/") and not name.startswith("terminal:/lua/")]
    if not terminals:
        raise ValueError("Save a workspace layout with an open process terminal first.")

    with tempfile.TemporaryDirectory(prefix="unicomm-terminal-") as directory:
        root = Path(directory)
        workspace = root / "workspace"
        metadata = workspace / ".unicomm"
        metadata.mkdir(parents=True)
        (root / "config.json").write_text(json.dumps({"workspace": workspace.as_uri(), "theme": 0}))
        default_config = Path(__file__).resolve().parents[2] / "resources/config/config.json"
        config = json.loads(default_config.read_bytes())

        # Only the probe runs. Redirect any saved document pages into the temporary workspace.
        replacements = {url: f"terminal:/smoke/{i}" for i, url in enumerate(terminals)}
        for i, dock in enumerate(layout["allDockWidgets"]):
            name = dock["uniqueName"]
            if name.startswith("file:"):
                sample = workspace / f"sample-{i}.txt"
                sample.touch()
                replacements[name] = sample.as_uri()
        layout_text = json.dumps(layout)
        for old, new in replacements.items():
            layout_text = layout_text.replace(json.dumps(old), json.dumps(new))
        config["mainConfig"]["state"] = base64.b64encode(layout_text.encode()).decode()
        config["terminalConfig"]["terminals"] = [{
            "id": "smoke", "name": "Terminal smoke test",
            "program": Path(os.environ["ComSpec"]).as_uri(),
            "arguments": '/d /c "echo VTERM-SMOKE & echo terminal-started>vterm-smoke.ok"',
            "workingDirectory": workspace.as_uri(),
        }]
        (metadata / "config.json").write_text(json.dumps(config))

        plugins = subprocess.check_output(["qtpaths6", "--query", "QT_INSTALL_PLUGINS"], text=True).strip()
        env = dict(os.environ, QT_QPA_PLATFORM="offscreen", QT_QUICK_BACKEND="software",
                   QT_QPA_PLATFORM_PLUGIN_PATH=str(Path(plugins) / "platforms"))
        log = root / "run.log"
        marker = workspace / "vterm-smoke.ok"
        with log.open("wb") as output:
            process = subprocess.Popen([executable], cwd=root, env=env, stdout=output, stderr=output)
            try:
                deadline = time.monotonic() + 30
                while process.poll() is None and time.monotonic() < deadline:
                    if marker.exists() and marker.read_text().strip() == "terminal-started":
                        print("PASS: UniComm opened a terminal and ran cmd.exe through ConPTY.")
                        return
                    time.sleep(0.1)
                raise RuntimeError(log.read_text(errors="replace")[-4000:])
            finally:
                if process.poll() is None:
                    subprocess.run(["taskkill", "/PID", str(process.pid), "/T", "/F"],
                                   stdout=subprocess.DEVNULL, check=False)
                    process.wait(timeout=10)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("saved_workspace", type=Path)
    args = parser.parse_args()
    run(args.executable.resolve(), args.saved_workspace.resolve())
