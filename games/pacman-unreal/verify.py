"""Run the real Win64 project, then validate only its fresh test captures."""
import argparse
from array import array
import json
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parent
parser = argparse.ArgumentParser()
parser.add_argument('--engine', type=Path, default=Path('D:/Unreal/UE_5.9'))
parser.add_argument('--package', type=Path, help='Windows directory containing Rift.exe')
parser.add_argument('--obs', action='store_true', help='Record the last test run in a visible game window via OBS')
args = parser.parse_args()
if args.package:
    game = [args.package / 'Rift.exe']
    saved = args.package / 'Rift/Saved'
else:
    game = [args.engine / "Engine/Binaries/Win64/UnrealEditor.exe", root / "Rift.uproject",
            "-game", "-NoLiveCoding",
            "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False"]
    saved = root / "Saved"
out = saved / "PsyUnreal"
before = set(out.glob("ue_*"))
capture_options = (["-RiftObsTest", "-ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1"] if args.obs
                   else ["-RenderOffscreen", "-NoSound"])
subprocess.run([*game, "-RiftTest", *capture_options, "-Unattended", "-NoSplash",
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
        assert meta["metadata"]["equipment"]["record"] == args.obs
        assert report["codes"] == [241, 10, 11, 12, 242], report
        assert report["clock_pairs"] >= 3, report
        assert meta["recording"]["end_reason"] == "operator_stop"
        assert any(r["event_tag"] == "release" and r["payload"]["detail"] == 0 for r in rows)
        if args.obs:
            receipt = json.loads((folder / "bridge.json").read_text(encoding="utf8"))["obs"]
            video = folder / receipt["video"]
            assert not receipt["paused"] and not receipt["scene_changed"]
            probe = json.loads(subprocess.check_output(["ffprobe", "-v", "error", "-show_entries",
                               "format=duration:stream=codec_type,width,height", "-of", "json", video]))
            assert {"audio", "video"} <= {s["codec_type"] for s in probe["streams"]}
            anchors = [r["timestamp_usec"] for r in rows if r["event_tag"] == "sync_pulse"]
            span = (anchors[-1] - anchors[0]) / 1e6
            duration = float(probe["format"]["duration"])
            assert span - .2 <= duration <= span + 5, (duration, span)
            decode = ["ffmpeg", "-v", "error", "-i", video]
            samples = array("h", subprocess.check_output(decode + ["-vn", "-ac", "1", "-ar", "16000", "-f", "s16le", "-"]))
            assert max(map(abs, samples), default=0) > 100, "No audible game audio"
            frames = subprocess.check_output(decode + ["-an", "-vf", "fps=5,scale=80:45,format=gray", "-f", "rawvideo", "-"])
            assert max(frames, default=0) > 150 and len(set(frames[i:i+3600] for i in range(0,len(frames),3600))) > 10
            print("OBS", video, "seconds", duration, "pulse interval", span, "audio peak", max(map(abs, samples)))
    codes = [r["payload"]["marker"]["code"] for r in rows if r["event_type"] == "marker"]
    assert codes == ([241, 10, 11, 12, 242] if mock else []), codes
    assert sum(r["event_tag"] == "turn" for r in rows) == 3
    assert any(r["event_tag"] == "spark_pickup" for r in rows)
    assert any(r["event_type"] == "state" for r in rows)
    print("OK", report, "offline", codes)
assert modes == {(True, False), (False, False), (False, True)}
