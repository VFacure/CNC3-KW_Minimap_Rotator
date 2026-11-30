# Minimap Rotator for C&C 3: Kane's Wrath

**Your camera turns. Now your minimap turns with it.**

Hold **Alt** and the minimap rotates with your view, so the radar always matches the battlefield in front of you. In
skirmish and on the Global Conquest strategic map alike.

<!-- Screenshot: the rotated minimap in a Kane's Wrath skirmish. -->

## What you get

- **A minimap that follows the camera.** Hold Alt and terrain, fog of war, unit icons and the camera box all rotate
  together.
- **On the battlefield and the strategic map.** Both the tactical radar and the Global Conquest map are supported.
- **Clicks still land where you aim.** Click the rotated minimap and the camera goes exactly where you clicked.
- **Nothing squashed.** The scale stays fixed, and rectangular maps fill the whole minimap window.
- **Works with your mods.** One small DLL beside the game: no `.big` file, no injector, no network code, and it never
  changes the game's files on disk. Played in Kane's Wrath 1.2 with mods.

## Install

1. Close Kane's Wrath.
2. Download the ZIP from [Releases](https://github.com/VFacure/CNC3-KW_Minimap_Rotator/releases/latest).
3. Put `dinput8.dll` beside `cnc3ep1.dat` in the game's `RetailExe/1.2` folder (the game version mods run on).
   Steam and EA App players who also play without mods can put a second copy in `RetailExe/1.3`.
4. Start the game and hold **Alt** while you rotate the camera.

**Uninstall:** close the game and delete `dinput8.dll`. If another mod or wrapper already uses a `dinput8.dll`, don't
overwrite it: the two need a compatibility fix first.

## Compatibility

- **Kane's Wrath 1.2** (retail, The First Decade, Origin/EA App and Steam), including the 4 GB (Large Address Aware)
  patched game, and **1.3**, the 2025 update Steam and the EA App run without mods. No file hash is checked: the
  engine code is found by its instructions.
- Don't install it into Tiberium Wars. For Tiberium Wars, get
  [Minimap Rotator for Tiberium Wars](https://github.com/VFacure/CNC3-TW_Minimap_Rotator).
- If it doesn't recognise your game's engine (an unpatched 1.0 or 1.1, say), it stays off, the game plays normally and
  its log says which part of the engine it did not find.
- Goes well with [Zoom Limit Remover for Kane's Wrath](https://github.com/VFacure/CNC3-KW_Zoom_LimitRemover): the two
  run together.

## Credits

- Hooks by [MinHook](https://github.com/TsudaKageyu/minhook) (Tsuda Kageyu, BSD licence).
- Command & Conquer 3 is a trademark of Electronic Arts. This mod is not affiliated with or endorsed by EA.

---

## For modders / building from source

### KW-specific integration

Every engine site is found by its instructions (`source/kw_engine.c`), never at a fixed address, and there is no executable SHA, timestamp or exact-size allowlist: the camera projection helper and its two globals, the tactical and strategic-map radar updates, the view-box renderer and its two vtable slots, the click-coordinate parser and its twelve call sites, both radar gadget vtables, and the APT getter and setter. The signatures come from 1.2 with moved addresses, call targets and jump distances wildcarded, and each must match the expected number of times. If a site is missing or ambiguous, nothing is hooked, DirectInput keeps forwarding, and the log names the site. Kane's Wrath 1.2 and the 2025 update (1.3) hold the same code at different addresses, and both resolve; on 1.2 every site is where the 1.0.x releases had it. It forwards DirectInput calls to Windows.

### Validation

Offline tests read actual KW 1.2 and 1.3 engine files (never run them), check every site of both builds, reject a changed instruction, a moved call, an extra vtable slot and an ambiguous match, accept 4GB/header edits, exercise the input wrapper ABI, rendering/graphics state, inverse coordinates, layout and proxy forwarding. The tactical and strategic gadget layout paths are both covered.  These checks do not claim campaign gameplay coverage.

A KW 1.2 / Flaming Resonance GDI skirmish loaded this DLL together with Zoom Limit Remover: native hooks and the D3D minimap composite initialized and rendered. Release 1.0.1 was then played in Kane's Wrath 1.2 with Flaming Resonance. The original v1.0.0 DLL and ZIP are unchanged; their packaged validation notes describe the earlier offline checkpoint.

### Changes in 1.1.0

Kane's Wrath 1.3 support, and no fixed addresses: every site is found by its instructions (see above).

### Performance note (1.0.1)

The camera-angle guard used to ask Windows whether four game pointers were readable on every frame, which is slow on the game's very large memory regions. It now re-validates every 30 frames and immediately whenever a pointer value changes, a check fails or the hook rebinds. Rotation behaviour is unchanged.

### Build

Use Zig 0.13.0 with `build.ps1`. Run `test.ps1 -ZigPath <zig.exe> -GameExecutable <KW 1.2 or 1.3 cnc3ep1.dat> -SkipBuild`, then `package.ps1 -SkipBuild`; the release files land in `release/`. This project is copied independently from TW Minimap Rotator 1.0.2.

MIT project code. MinHook retains its BSD license in THIRD-PARTY-NOTICES.txt. The DLL has no network or telemetry code.
