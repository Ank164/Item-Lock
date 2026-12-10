# Item Lock

Protect individual Skyrim inventory items from accidental dropping, selling or storage. Protected items display a padlock, while other copies remain unlocked and usable.

## Features

- Lock or unlock the selected item with **K**.
- Protect individual copies, including separate copies of the same item type.
- Inventory padlock icons without replacing menu SWFs.
- Drop, sale and container-storage protection.
- Locks persist through saving and loading.
- Settings through **Item Lock / Settings** in SKSE Menu Framework.
- No ESP or Papyrus scripts.

Tested on Skyrim **1.7.104.0** with Vel'dun UI.

## Requirements

- Skyrim SE with the modern AE layout (1.6.629+). SE 1.5.97 and VR are unsupported; the tested runtime is 1.7.104.0.
- [SKSE](https://skse.silverlock.org/) matching your game version.
- [Address Library](https://www.nexusmods.com/skyrimspecialedition/mods/32444) matching your game version.
- [SkyUI](https://www.nexusmods.com/skyrimspecialedition/mods/12604) or compatible inventory menus.
- [SKSE Menu Framework 3](https://www.nexusmods.com/skyrimspecialedition/mods/120352).

## Installation

Install the **Item-Lock-0.1.2.zip** release archive with MO2 or Vortex and enable it. The archive has the standard Data-folder layout. For a manual installation, copy its contents into the game's Data folder.

When upgrading, remove the previous version before installing this release. Existing saved item locks remain compatible. The installed files are:

```text
SKSE/Plugins/ItemLock.dll
SKSE/Plugins/ItemLock.ini
```

## Usage

Select an item in the inventory and press **K** to toggle its lock. A padlock appears beside protected items. Unlock an item before dropping, selling or storing it. Equipping remains available.

Open **Item Lock / Settings** in SKSE Menu Framework to change the toggle key, protection options or icon visibility. Settings are saved in `SKSE/Plugins/ItemLock.ini`.

Locks are saved with each character in the SKSE co-save. Keep the matching `.skse` file when copying or backing up saves.

## Compatibility

- Gold, potions and ingredients cannot be locked.
- Protection applies to standard inventory, barter and container menus. Crafting, scripted removals, automatic sale/deposit systems, QuickLoot and disarm effects are outside its scope.
- If a menu merges a protected copy into a multi-item row, the new lock is cancelled rather than protecting every copy.
- Moving an item with protection disabled can change its engine identity.

Loading diagnostics are written to `ItemLock.log` in the SKSE log folder.

## Build

Requires Windows, MSVC with C++23 support, CMake 3.25+ and vcpkg. Set `VCPKG_ROOT` to your vcpkg checkout. Select the Visual Studio generator installed on your machine.

```powershell
git clone https://github.com/Ank164/Item-Lock.git
cd Item-Lock
cmake -S . -B build -G 'Visual Studio 18 2026' -A x64 "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release --target ItemLock LockCodecTests --parallel 6
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --component Runtime --prefix package
```

CMake fetches a pinned, SHA256-verified CommonLibSSE-NG source archive. An existing checkout at the pinned revision can be supplied with `-DCOMMONLIBSSE_NG_PATH=C:/path/to/CommonLibSSE-NG`. Dependency versions are pinned through vcpkg. The release includes project and dependency source archives.

## Credits and license

Inspired by [Keepsakes by Mattiewagg](https://www.nexusmods.com/skyrim/mods/67831) and the [SSE port by Duckzilla](https://www.nexusmods.com/skyrimspecialedition/mods/17824). No original Keepsakes files are included.

GNU GPL version 3. See [LICENSE](LICENSE) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for library credits and license terms.

Developed with OpenAI Codex; most project-specific code was AI-generated.
