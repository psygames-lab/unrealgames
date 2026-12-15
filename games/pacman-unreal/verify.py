"""Run the real Win64 project, then validate only its fresh test captures."""
import argparse
import json
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parent
parser = argparse.ArgumentParser()
parser.add_argument('--engine', type=Path, default=Path('D:/Unreal/UE_5.9'))
parser.add_argument('--package', type=Path, help='Windows directory containing Rift.exe')
args = parser.parse_args()
if args.package:
    game = [args.package / 'Rift.exe']
    saved = args.package / 'Rift/Saved'
else:
    game = [args.engine / "Engine/Binaries/Win64/UnrealEditor.exe", root / "Rift.uproject",
            "-game", "-NoSound", "-NoLiveCoding",
            "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False"]
    saved = root / "Saved"
out = saved / "PsyUnreal"
before = set(out.glob("ue_*"))
subprocess.run([*game, "-RiftTest", "-RenderOffscreen", "-Unattended", "-NoSplash",
                "-windowed", "-ResX=1440", "-ResY=810", "-ForceRes", "-corelimit=4"], check=True)
log = (saved / "Logs/Rift.log").read_text(encoding="utf8", errors="replace")
assert "RIFT guest PASS" in log and "RIFT test ended" in log
captures = set(out.glob("ue_*")) - before
assert len(captures) == 3, captures
modes = set()
for folder in sorted(captures):
    report = json.loads(subprocess.check_output([sys.executable, root.parents[2] / "psyspec/check.py", folder,
                         "--rules", root / "telemetry/marker_config.json"]))
    meta = json.loads(next(folder.glob("*manifest.json")).read_text(encoding="utf8"))
    rows = [json.loads(line) for line in next(folder.glob("*events.jsonl")).read_text(encoding="utf8").splitlines()]
    assert meta["participant_label"] == "QA1"
    mock = meta["metadata"]["offline_mock"]
    live = "equipment" in meta["metadata"]
    modes.add((mock, live))
    if live:
        assert report["codes"] == [241, 10, 11, 12, 242], report
        assert report["clock_pairs"] >= 3, report
        assert meta["recording"]["end_reason"] == "operator_stop"
        assert any(r["event_tag"] == "release" and r["payload"]["detail"] == 0 for r in rows)
    codes = [r["payload"]["marker"]["code"] for r in rows if r["event_type"] == "marker"]
    assert codes == ([241, 10, 11, 12, 242] if mock else []), codes
    assert sum(r["event_tag"] == "turn" for r in rows) == 3
    assert any(r["event_tag"] == "spark_pickup" for r in rows)
    assert any(r["event_type"] == "state" for r in rows)
    print("OK", report, "offline", codes)
assert modes == {(True, False), (False, False), (False, True)}
