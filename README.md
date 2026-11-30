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
  changes the game's files on disk. Played in Kane's Wrath 1.2 with Flaming Resonance.

## Install

1. Close Kane's Wrath.
2. Download the ZIP from [Releases](https://github.com/VFacure/CNC3-KW_Minimap_Rotator/releases/latest).
3. Put `dinput8.dll` in the game's `RetailExe/1.2` folder, beside `cnc3ep1.dat`.
4. Start the game and hold **Alt** while you rotate the camera.

**Uninstall:** close the game and delete `dinput8.dll`. If another mod or wrapper already uses a `dinput8.dll`, don't
overwrite it: the two need a compatibility fix first.

## Compatibility

- **Kane's Wrath 1.2**, including the 4 GB (Large Address Aware) patched game. The 1.3 community build is not
  supported yet.
- Don't install it into Tiberium Wars. For Tiberium Wars, get
  [Minimap Rotator for Tiberium Wars](https://github.com/VFacure/CNC3-TW_Minimap_Rotator).
- If it doesn't recognise your game's engine, it simply stays off and the game plays normally.
- Goes well with [Zoom Limit Remover for Kane's Wrath](https://github.com/VFacure/CNC3-KW_Zoom_LimitRemover): the two
  run together.

## Credits

- Hooks by [MinHook](https://github.com/TsudaKageyu/minhook) (Tsuda Kageyu, BSD licence).
- Command & Conquer 3 is a trademark of Electronic Arts. This mod is not affiliated with or endorsed by EA.

---

## For modders / building from source

### KW-specific integration

The port targets the installed x86 KW 1.2 engine layout. It has no executable SHA, timestamp or exact-size allowlist. The actual camera, APT APIs, both tactical and strategic-map radar updates, two view-box slots and twelve input call sites are validated before use. Different KW layouts require matching hook locations; 1.3 is not assumed interchangeable. It forwards DirectInput calls to Windows.

### Validation

Offline tests inspect actual KW engine code, reject changed instructions, accept 4GB/header edits, exercise the input wrapper ABI, rendering/graphics state, inverse coordinates, layout and proxy forwarding. The tactical and strategic gadget layout paths are both covered.  These checks do not claim campaign gameplay coverage.

A KW 1.2 / Flaming Resonance GDI skirmish loaded this DLL together with Zoom Limit Remover: native hooks and the D3D minimap composite initialized and rendered. Release 1.0.1 was then played in Kane's Wrath 1.2 with Flaming Resonance. The original v1.0.0 DLL and ZIP are unchanged; their packaged validation notes describe the earlier offline checkpoint.

### Performance note (1.0.1)

The camera-angle guard used to ask Windows whether four game pointers were readable on every frame, which is slow on the game's very large memory regions. It now re-validates every 30 frames and immediately whenever a pointer value changes, a check fails or the hook rebinds. Rotation behaviour is unchanged.

### Build

Use Zig 0.13.0 with `build.ps1`. Run `test.ps1 -ZigPath <zig.exe> -GameExecutable <KW1.2/cnc3ep1.dat> -SkipBuild`, then `package.ps1 -SkipBuild`. This project is copied independently from TW Minimap Rotator 1.0.2.

MIT project code. MinHook retains its BSD license in THIRD-PARTY-NOTICES.txt. The DLL has no network or telemetry code.
