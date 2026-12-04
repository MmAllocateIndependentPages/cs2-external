# cs2-external

extremely shitcoded external base for cs2 (counter-strike 2). nothing special, just a base to build on or learn from. auto-dumps all offsets at runtime by pattern scanning client.dll and walking source 2's schema system directly from memory. no hardcoded offsets, no dependency on external offset dumps. if valve updates cs2 and the schema field offsets change, it just works. if they change the actual instruction patterns in the binary, you'll need to update the sigs in `dumper.cpp`.

made for learning and research purposes. if you're trying to understand how external overlays, memory reading, runtime offset dumping, or entity iteration works in source 2, this is a decent starting point.

## features

- **runtime offset dumping** – scans patterns in client.dll and walks the SchemaSystem to dump every class and field offset fresh each launch
- **esp** – box, name, health bar with hp text, snaplines, distance, skeleton (full bone chain)
- **aimbot** – mouse aimbot with smoothing, fov circle, sticky aim, customizable hotkey with hold/toggle mode
- **overlay** – transparent gdi overlay, doesn't steal focus from cs2
- **menu** – toggle with INSERT, draggable, tabbed (esp + aimbot), click-through when closed

## how to use

1. open cs2 and join a match
2. run `cs2_external.exe` (run as admin)
3. press INSERT to open the menu

build it yourself:

1. open a developer command prompt (or run vcvarsall.bat x64)
2. `cd` to this folder
3. `cl /std:c++20 /EHsc /O2 /Fe:build/cs2_external.exe src/main.cpp src/core/memory.cpp src/core/scanner.cpp src/core/dumper.cpp src/render/render.cpp src/ui/ui.cpp /I src /link user32.lib gdi32.lib msimg32.lib advapi32.lib`

## how it works

- reads cs2 process memory externally using `ReadProcessMemory` (no injection, no driver)
- pattern scans client.dll for global offsets (entity list, view matrix, local player, etc)
- walks source 2's SchemaSystem to dump all class field offsets at runtime (~2600 classes, ~17000 fields)
- iterates the entity list using the controller/pawn split (CCSPlayerController → C_CSPlayerPawn)
- entity list uses two-level chunked lookup with 0x70 stride per identity
- reads bone positions from CSkeletonInstance for skeleton esp
- projects 3d positions to 2d screen using the view matrix
- aimbot works in screen-space: projects target head, computes pixel delta from crosshair, sends mouse_event
- draws everything on a transparent overlay window using GDI pixel rendering + UpdateLayeredWindow

## project structure

```
src/
  main.cpp              – entry point, overlay window, main loop
  core/
    types.h             – vec3, vec2, mat4
    memory.h/.cpp       – process memory reader
    scanner.h/.cpp      – pattern scanner with rip resolution
    dumper.h/.cpp       – runtime offset dumper (schema system walker)
  render/
    render.h/.cpp       – gdi pixel rendering, world-to-screen
  ui/
    ui.h/.cpp           – esp, aimbot, menu
  utils/
    console.h           – colored console output
```

## updating

schema offsets (field offsets like `m_iHealth`, `m_iTeamNum`, etc) update automatically every launch since they're dumped from the schema system live. global offsets (entity list, view matrix, local player, etc) are found by pattern scanning – if valve changes the surrounding code, the sigs in `dumper.cpp` need updating. the patterns are short byte sequences that match specific instructions referencing those globals.

## disclaimer

this is for educational and research purposes only. use at your own risk.
