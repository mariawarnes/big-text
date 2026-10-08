# Big Text 1.0.0

Release prepared: 8 October 2026.

The first numbered release brings the text-resizing and layout work from 0.2.26 into a distribution with a clean installation guide, matching source archive and thumbnail.

The release is named **Big Text**, with matching thumbnail, download names, plugin display name and in-game notifications. Existing `ReadableSkyrim.dll`, `ReadableSkyrim.ini` and log filenames remain for upgrade compatibility.

- Adjustable 100–250% text size, with 125% defaults and configurable shortcuts.
- Saved global size and toggle state restored on the next launch.
- Independent INI percentages for books, dialogue, journal, map, skills, inventory, SkyUI, subtitles and other areas.
- Layout adjustments for journal scrolling, headers, confirmation prompts, item cards, map labels, notifications and button artwork.
- Dialogue reveal and item-card fade wrappers retain native animation control while their containing groups resize.
- Runtime/loader metadata identifies version 1.0.0. Development crash-dump capture is disabled by default and available as an explicit build option.

The source archive includes pinned dependency sources and the required licenses. The mod ZIP contains the SKSE plugin, default INI and documentation, without game assets or development dumps.

## Validation status

Local in-game iteration has used Skyrim 1.7.104 with SKSE 2.3.1. Other declared runtime targets have not received equivalent visual testing. The final dialogue-reveal and item-card fade changes await user confirmation in game. Run the accompanying checklist when using other interface replacements or larger sizes.

The release runs the existing 15 automated checks, including loader metadata, persistence, independent sizes, layout geometry and animation-container selection. Results and SHA-256 values accompany the packaged release.
