# Big Text 1.0

Enlarge Skyrim's interface text with adjustable sizes, keyboard shortcuts and separate settings for books, dialogue, menus and SkyUI. The default is **125%**, adjustable from **100% to 250%**. Your chosen size is saved for the next launch.

Big Text is an SKSE plugin for Windows Skyrim Special Edition and Anniversary Edition. It preserves existing fonts and translations and includes layout adjustments for item cards, journal panels, map labels, notifications and button prompts. It supplies no replacement game interface assets, ESP, Papyrus scripts or MCM.

## Requirements

- Skyrim SE/AE on Windows x64. The plugin targets **1.5.97**, **1.6.x**, **1.7.99** and **1.7.104**; local in-game testing has used **1.7.104**. Other target versions have not received the same visual testing.
- [SKSE64](https://skse.silverlock.org/) matching your executable. The local 1.7.104 setup uses SKSE 2.3.1.
- [Address Library for SKSE Plugins](https://www.nexusmods.com/skyrimspecialedition/mods/32444) with the database matching your executable.
- Microsoft Visual C++ v14 x64 redistributable at least as recent as the compiler used to build the DLL.

SkyUI is optional. Original/Legendary Edition, VR, consoles, Game Pass and Epic releases are not targets.

## Installation and updates

1. Install the requirements, then install `BigText-1.0.0.zip` through Mod Organizer 2 or Vortex.
2. For manual installation, copy the ZIP's `SKSE` folder into Skyrim's `Data` folder.
3. Launch through SKSE. Start at the default size, then adjust to suit your display.

When upgrading, fully close Skyrim and preserve your existing `Data/SKSE/Plugins/BigText.ini` if your mod manager offers to replace it. The supplied INI contains the defaults.

To uninstall, close Skyrim and disable the mod in your manager. Manual installs can remove `BigText.dll` and `BigText.ini` from `Data/SKSE/Plugins`.

## Controls

| Key | Action |
| --- | --- |
| F6 | Reduce size by 10 percentage points |
| F7 | Increase size by 10 percentage points |
| F8 | Toggle original size / configured size |
| F10 | Reload the INI |

The global size and original-size toggle are saved automatically. After toggling to original size, F6/F7 start from 100%. Shortcut bindings use DirectInput scan codes in `[Keys]`; `0` disables a shortcut. Controller users can edit the INI or map a controller button to a shortcut.

## Independent text sizes

Edit `Data/SKSE/Plugins/BigText.ini`, or your mod manager's active copy. `Scale=1.50` under `[General]` means 150% globally. The `[TextSizes]` section uses percentages:

```ini
[TextSizes]
Books=175
SkyUI=125
Inventory=150
Dialogue=150
Journal=150
MessageBoxes=150
```

`0` inherits the global size, `100` uses original size, and `250` is the maximum. Available areas are `HUD`, `Dialogue`, `Inventory`, `Magic`, `Barter`, `Container`, `Journal`, `Books`, `Map`, `Skills`, `MainMenu`, `MessageBoxes`, `Subtitles`, `SkyUI`, `Console` and `Other`.

Two switches under `[General]`:

- `ScaleMainMenu=0` leaves the start menu (title, load and save screens) completely untouched. The default is `1`.
- `RepaginateBooks=0` enlarges existing book pages only, without repaginating. The default is `1`, which flows enlarged book text onto additional pages.

F6/F7 change the global size; explicit area percentages stay fixed. F8 restores all areas to original size and F10 reloads INI edits. The legacy `[Menus]` multipliers apply when the corresponding percentage is zero. `SkyUI` takes precedence for recognized SkyUI item menus and tabular lists; it does not target every third-party MCM panel.

For spoken subtitles, enable Dialogue Subtitles and General Subtitles in Skyrim's Settings > Display. This mod resizes existing subtitles without changing their timing or enabling them.

## Compatibility and support

Very large text or long translations can exceed a panel's available space. Some layouts fit below the requested size to remain usable. Custom interface replacements that rename or restructure native controls may need their own adapters. Test your chosen sizes with your installed UI mods.

The log is `Documents/My Games/Skyrim Special Edition/SKSE/BigText.log`. When reporting an issue, include the game/SKSE version, UI mods, text size, steps to reproduce and a screenshot. The 1.0 public build does not install the development crash-dump handler.

See [release notes](docs/RELEASE-NOTES-1.0.0.md) and the [in-game test checklist](docs/TESTING.md). Automated tests verify calculations and adapters; they do not render Skyrim. The latest dialogue-reveal and item-card fade changes still need final in-game confirmation.

## Source and building

`BigText-1.0.0-source.zip` contains project source and pinned dependency sources. In a Visual Studio developer shell, run the supplied `Build-BundledSource.ps1`, or configure the repository with CMake and build Release:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure
```

Development dump capture can be enabled explicitly with `-DBIGTEXT_ENABLE_CRASH_CAPTURE=ON`. It is off by default. The [development history](docs/DEVELOPMENT-HISTORY.md) records earlier iterations.

## Licensing

Original project code is MIT licensed. The linked DLL uses CommonLibSSE-NG and is distributed under GPL-3.0-or-later with the library's supplied exceptions. Corresponding source, dependency licenses and exceptions are supplied. Skyrim and its assets belong to their respective owners; the mod contains no game assets.
