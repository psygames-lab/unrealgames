# Rift Run · Port Meridian

An original Unreal Engine 5.9 maze chase for Windows. Pilot a gold skimmer over a rain-slick harbor. Collect 100 sparks and four green cores while three sentries try to intercept you. A core gives six seconds of overdrive. During that time, ram sentries to disable them and build a combo. Clear all 104 pickups before losing three hulls.

![Port Meridian inside Unreal Engine](docs/Port.png)

## Play

Open `dist/Windows/Rift.exe` in a local build. Keep the Windows folder together. Guest play works offline without an editor, participant code or lab service.

| Key | Action |
|---|---|
| Enter, Space or click | Launch or retry |
| Arrows or WASD | Hold to move, release to stop in place. Hold the current direction and press the next one early to turn at the junction. The newest key takes priority. |
| V | Toggle the overhead map. Useful for planning a route. |
| C | Toggle a low camera near the deck. |
| Space or P | Pause or resume during play. Press a direction again after resuming. |
| M | Toggle sound effects |
| F2 or Esc | End the run and return to the title |
| Q or Quit on the title | End the run, finish recording and quit. Esc also quits from the title. In Study Tools, Q types a letter and Esc cancels. |

[Low camera](docs/Low.png) · [Chase camera](docs/Chase.png) · [Full circuit](docs/Circuit.png)

## Build and check

Place `psyunreal` beside `unrealgames`, or install the source plugin in `Plugins/PsyUnreal`. The PowerShell launcher creates a local directory junction for the sibling layout. Use UE 5.9, MSVC x64 Build Tools, Windows SDK and a .NET Framework SDK. Pass `-Engine 'D:\Unreal\UE_5.9'` to override the engine location.

```powershell
.\Play.ps1                # Build the editor target and run the game
.\Play.ps1 -Editor        # Open the editor, then press Play
.\Play.ps1 -BuildOnly     # Build without launching
.\Play.ps1 -Package       # Build and cook Win64 Development into dist/Windows
```

The editor opens an empty Entry map. [Harbor.cpp](Source/Rift/Harbor.cpp) instantiates the scene at play time, including animated rain, moving trains, the fleet, local lights and three cameras. The native materials are in `Content/Harbor`. This build uses DX11 with screen-space reflections. The editor project enables Epic's MCP at `http://127.0.0.1:18059/mcp`. Standalone play does not need the server.

Place `psyspec` alongside `unrealgames` and install its Python checker dependencies. For the live Mock test, place the CLI distribution at `../../../psybridge/dist/PsyBridge/PsyBridge.exe` with its `_internal` folder. Packaging copies that folder next to Rift.exe if available. Guest, local and offline modes work without it. Tests run offscreen, overwrite five named test screenshots and save three synthetic QA1 sessions. Use the staged copy to keep the distribution free of test sessions.

```powershell
python verify.py
python verify.py --package Saved/StagedBuilds/Windows
python verify.py --package Saved/StagedBuilds/Windows --obs
```

[Automated play](Source/Rift/RiftTest.cpp) exercises stopping, early and late turns, focus loss, pause, a full clear, a loss and a retry. Each recorded run has three steering inputs. The final run exits with Q and checks the Bridge replies against the SDK log.

The optional `--obs` test opens a visible window and enables video for the last QA1 session. It needs OBS, the updated PsyBridge CLI, FFmpeg and ffprobe. It checks the archive, video duration, changing frames, audible samples and marker receipts. Keep the window open until the test exits.

## Study Tools

Obtain consent before using a participant code. Use F1 from the title and enter a pseudonymous code. Tab cycles through local logging, offline Mock and PsyBridge live Mock. Enter applies the settings. Clear the code and apply to restore guest play. Settings stay in memory across retries until cleared or the game exits.

### Record a game window

Use the Windows build or launch with `-game`. Keep one Rift window open. OBS must be idle with WebSocket enabled, studio mode off and global microphone and desktop inputs muted. Do not change scenes or pause OBS during capture.

1. In **F1 → Study Tools**, enter a participant code and press **F3** for OBS video plus live Mock. F3 again returns to live Mock without video.
2. Press Enter to apply and Enter to launch. Wait for **REC / OBS** before steering. OBS records the game window and its application audio, including in-game pauses.
3. End with F2, Esc or Q and let the game finish saving. The session folder contains `*_gameplay.*`, `bridge.json`, raw events, the manifest, clocks and marker receipts. Check for `obs.status = archived` and `recording.complete = true`. Verify the picture and audio before collecting study data.

The HUD briefly shows SYNC 241 and SYNC 242 near the corresponding SDK events. Rendering, encoding and audio introduce latency. These cues are for reviewing alignment and do not measure physical display onset.

| Decision | Rift Run 1.2.0 with PsyUnreal 0.3.0 |
|---|---|
| Entry and controls | Guest has no research capture. F1 opens Study Tools, Esc cancels setup. During recording the HUD shows LOG ON or LOG + MOCK. F2 or Esc stops. |
| Boundaries | Launch opens one session and one block. The first legal direction starts a round. After hull loss, steer to start another round. Pause freezes simulation within the block. Victory, defeat or operator stop closes the session. A retry starts a new session. |
| Data | [rift.harbor 1.0.0](telemetry/marker_config.json) maps round_start, pause, resume, pickups of cores, sentry collisions and outcomes. Ordinary sparks and turns have no marker. The simulation advances at 60 Hz with pilot samples every six ticks while moving through the game. No study overrides. |
| Devices | Launch, steer, pause, resume, stop produces mock codes 241 → 10 → 11 → 12 → 242 if no other marked events occur. Offline Mock writes local events. Live Mock launches a private PsyBridge process and waits for its receipts before quitting. F3 adds OBS video. No physical marker output. |
| Review | Open `Rift/Saved/PsyUnreal` in a package or `Saved/PsyUnreal` in source. Look for a closed manifest with complete set to true and zero drops. The end reason distinguishes an operator stop from a win. Closing the window mid-run can leave an incomplete session. No deterministic replay is captured. |

Game samples include simulation tick, grid coordinates, score, hull count, remaining pickups, nova ticks and camera. For turns, `detail` is a grid offset (left −1, right +1, up −17, down +17). For releases it is the remaining direction or zero when stopped. For pickups it is the tile index, and for collisions it is the sentry index. Timestamps come from the SDK's monotonic clock.

```powershell
python ..\..\..\psyspec\check.py <session-directory> --rules telemetry\marker_config.json
```
