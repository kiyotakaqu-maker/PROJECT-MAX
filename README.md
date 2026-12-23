# PROJECT MAX: NIGHTFALL — Maximum Edition (C++17 / Raylib)

A substantially expanded playable vertical slice for Windows 10/11 x64. This is source code plus a Windows CI build workflow; it is **not** falsely labeled as a finished AAA release or a prebuilt EXE.

## Included gameplay
- Third-person camera, mouse look, crosshair, WASD movement and sprint/stamina.
- Three weapon archetypes: compact pistol/SMG, heavy breacher and fast Vector-style SMG.
- Shooting, ammo, reloads, spare ammo and weapon switching (`1`–`3`).
- Enemy archetypes, pursuit, melee attacks, stagger, health bars and escalating reinforcements.
- Phantom Dash, Overdrive, grenades, medkits, armor and combo streaks.
- Mission flow: secure the cache, carry the objective to extraction, earn mission cash.
- Procedural night-city layout, buildings, street props, neon mission markers and HUD.
- Synthesized sound effects generated at runtime (no external copyrighted audio).
- Save/load of persistent cash, mission count, selected weapon and upgrade slot.

## Controls
| Key | Action |
|---|---|
| WASD | Move |
| Mouse | Aim |
| Left mouse | Fire |
| Shift | Sprint |
| R | Reload |
| 1 / 2 / 3 | Switch weapon |
| Q | Phantom Dash |
| E | Overdrive |
| G | Grenade |
| H | Medkit |
| F | Interact with objective |
| F5 / F9 | Save / load |
| Esc | Pause / resume |

## Build the Windows EXE automatically
1. Open **Actions** in this repository.
2. Run **Build PROJECT MAX Windows x64** (or push a commit to `main`).
3. Download the `PROJECT_MAX-Windows-x64` artifact from the completed workflow.
4. Extract it and double-click `PROJECT_MAX.exe`.

The workflow uses a Windows runner, CMake and the Raylib 5.5 source dependency. It packages the EXE into a ZIP artifact.

## Build locally on Windows
Install Visual Studio 2022 Build Tools (Desktop development with C++) and CMake 3.20+.
Run `build_windows.bat`. It fetches Raylib 5.5 on first configure and produces `build\Release\PROJECT_MAX.exe`.

## Honest production status
This edition expands the playable systems and presentation, but it is still an indie-scale procedural prototype. Character/building geometry is generated in code, not hand-authored high-poly assets; animations are currently pose/silhouette approximations, not a full motion-captured skeletal animation set. It does not yet contain a complete campaign, voiced dialogue, traffic simulation, full destructible cover, multiplayer, or a finished AAA art/audio pipeline. Those require dedicated 3D assets, animation, level design, QA and iteration. The project is structured as a foundation for those additions rather than pretending they already exist.

## Tech
- C++17
- Raylib 5.5
- CMake
- Windows x64 target
