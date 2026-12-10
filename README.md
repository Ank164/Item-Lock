# Item Lock

A native Skyrim SKSE plugin that protects **individual inventory items** from accidental dropping, selling or storage. It draws inventory padlocks and provides settings through SKSE Menu Framework.

Inspired by [Keepsakes by Mattiewagg](https://www.nexusmods.com/skyrim/mods/67831) and its [SSE port by Duckzilla](https://www.nexusmods.com/skyrimspecialedition/mods/17824). This independent implementation does not include their ESP, Papyrus scripts, textures or artwork. The original source was inspected to understand its behavior; this project is not presented as a clean-room implementation or an endorsed continuation.

## Development status

Version 0.1.0. The DLL builds and persistence tests pass. User testing on Skyrim **1.7.104.0** confirmed:

- Only the marked copy receives a lock; additional copies form a separate unlocked stack.
- The locked copy cannot be dropped, while other copies remain droppable.
- The lock icon and protection persist through saving and reloading.

Barter sale and container-storage protection are implemented but still need in-game verification. Compatibility with other versions and inventory replacements is unverified. This is a development build.

## Requirements

- Modern AE-layout Skyrim SE, 1.6.629 or later; **only 1.7.104.0 has been tested**. SE 1.5.97 and VR are unsupported.
- Matching SKSE and Address Library.
- SkyUI-compatible inventory, barter and container menus. Vel'dun UI was used for the reported test.
- SKSE Menu Framework 3.

The original Keepsakes mod is **not required**. Do not run both systems together; this plugin leaves its hooks and settings inactive if Keepsakes.esp is loaded.

## Use

Select an inventory item and press **K** to toggle its lock. Gold, potions and ingredients cannot be locked. No L-key check is needed: protected entries have a padlock. Equipping remains available.

Settings control drop, sale and storage protection, icon visibility and the toggle key. Settings persist to the INI file. Locks belong to the character and are saved in the SKSE co-save; retain the matching `.skse` file with each save.

The public project name is **Item Lock**. To preserve compatibility with the tested development build, the internal DLL, INI, settings section and serialization identifiers currently retain the development name **KeepsakesNG / Keepsakes**:

```text
SKSE/Plugins/KeepsakesNG.dll
SKSE/Plugins/KeepsakesNG.ini
SKSE/Plugins/KeepsakesNG.pdb  (optional debugging symbols)
```

The settings page is currently **Keepsakes / Settings**. Changing the public project name does not discard existing locks. No SWF replacement or ESP is used.

## Limitations

- Protection covers standard inventory, barter and container menu callbacks. Crafting, scripted removals, automatic sale/deposit systems, QuickLoot and disarm effects are not intercepted.
- Original Keepsakes locks cannot be migrated reliably because it recorded item types rather than individual copies. MCM settings are not imported.
- Test removal of the original scripted mod on a disposable character or copied save first. Established-save migration is unverified.
- Identical stacks are split using engine extra-data copying, preserving enchantments, tempering, ownership and custom names. If a menu merges a newly protected copy into a multi-item row, the lock is cancelled instead of protecting the entire row.
- Moving an item when protection is disabled may change its identity. Cross-container identity retention is unverified.

## Build from source

Use Windows, MSVC with the Desktop development with C++ workload, CMake 3.25+ and vcpkg. Development used Visual Studio 2026; select an installed generator with C++23 support. Set `VCPKG_ROOT` to your vcpkg checkout.

```powershell
git clone https://github.com/Ank164/Item-Lock.git
cd Item-Lock
cmake -S . -B build -G 'Visual Studio 18 2026' -A x64 "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release --target KeepsakesNG LockCodecTests --parallel 6
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --component Runtime --prefix package
```

CMake downloads CommonLibSSE-NG revision `94faaed0c60eddd8347767f2d4d29a97c93bde8c`, verifies the archive's SHA256, and builds for the modern AE layout. An existing checkout at that revision can be supplied with `-DCOMMONLIBSSE_NG_PATH=C:/path/to/CommonLibSSE-NG`. The vcpkg baseline is pinned. Dependencies link statically with the release dynamic CRT.

`src/ExtraDataListCtor.cpp` supplies an upstream-derived constructor omitted from the pinned CommonLib implementation. It delegates initialization to the game engine. Provenance is recorded in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

The resulting `package/` directory is Data-shaped for installation as a separate MO2 mod. Build output, binaries, downloaded archives and research ActionScript are excluded from Git.

## Tests and remaining validation

The standalone persistence tests cover instance isolation, exact round trips, load-order remapping, removed forms, truncated/corrupt records, allocation bounds and empty new-game state. They do not simulate Skyrim's inventory engine.

Before general release, verify sale/storage blocking without gold or item-count changes, sorted/filtered selection, renamed and tempered items, recycled row icons, other characters' empty lock state, settings persistence and supported runtime versions. Loading diagnostics are in `KeepsakesNG.log` and `skse64.log`.

## License, credits and AI disclosure

GNU GPL version 3. See [LICENSE](LICENSE), [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md), and upstream notices under `licenses/`. Distributing compiled builds requires applicable notices and corresponding source, including matching dependencies and build instructions. A PDB is not source code.

The implementation was generated with **OpenAI Codex** from the user's feature requirements, then compiled, tested and iterated with the user. Most project-specific native code was AI-generated. Runtime confirmations above were reported by the user. Upstream library and API code retain their original authorship.
