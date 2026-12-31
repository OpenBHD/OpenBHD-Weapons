# OpenBHD Weapons

[![Build](https://github.com/OpenBHD/OpenBHD-Weapons/actions/workflows/build.yml/badge.svg)](https://github.com/OpenBHD/OpenBHD-Weapons/actions/workflows/build.yml)

3D iron sights and picture-in-picture optics for the original **Delta Force Black Hawk Down** with **Team Sabre 1.4.0.20**. The installer builds a separate single-player copy from your game files.

![CAR-15 at Weapons Range South](docs/screenshots/CAR15.webp)

## Install

1. Start the unmodified game once, create a player and exit. Allow 3 GB of free space.
2. Extract `OpenBHD-Weapons.zip` from [Releases](https://github.com/OpenBHD/OpenBHD-Weapons/releases). On Windows x64, open `OpenBHD-Weapons.exe`.
3. Select the original game folder, then a writable destination such as Documents.
4. Run `dfbhd.exe` from the new **OpenBHD Weapons** folder. Hold right click or mouse button 4 to aim.

The copied profile reserves right click. Rebind the original scope and alternate attack if needed. Saves stay in the new folder. Back them up before removing the folder. Install updates from the original game to a fresh location.

### Linux with Wine

Use a Wine prefix that supports both 32-bit and 64-bit applications. The second path must be new.

```sh
wine OpenBHD-Weapons.exe 'C:\Games\BHD' 'C:\Games\Weapons'
cd "${WINEPREFIX:-$HOME/.wine}/drive_c/Games/Weapons"
wine dfbhd.exe
```

## Weapons

| M16 aperture | M21 scope |
| --- | --- |
| ![M16](docs/screenshots/M16.jpg) | ![M21](docs/screenshots/M21.jpg) |

- **Iron sights** on the M16, M203, MP5, G3, M249, M240, M60, Remington shotgun, Colt and M9.
- **Live optics** on both CAR-15 variants, G36, PSG-1, M21, Barrett, M24 and MCRT. A second camera renders the lens while the main view stays wide.
- **Local conversion** updates 56 models, 31 animation clips and 43 texture sheets up to 2048 pixels. The game still controls bullet paths and spread.

Rendering twice can lower frame rates. Some effects may be absent inside the lens. Use the unmodified game for multiplayer. See [test coverage](docs/testing.md) and [build instructions](CONTRIBUTING.md).

## Project

Independent fan project. No retail files are included. The [MIT license](LICENSE) covers the project code. See [third-party rights](NOTICE.md) and [security reporting](SECURITY.md).

Development uses AI assistance, including GPT 6.3 Astra and other models.
