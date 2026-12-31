## Classic weapon overhaul

Adds three-dimensional iron sights, picture-in-picture optics and revised first-person weapon models and animations. The installer prepares a separate single-player copy from your local files.

### Install

1. Check that Team Sabre **1.4.0.20** starts and has a player profile.
2. Extract `OpenBHD-Weapons.zip`. Open `OpenBHD-Weapons.exe` on Windows x64 or Wine.
3. Select the game and a new destination outside it. Allow 3 GB of free space.
4. Start `dfbhd.exe` in the new copy. Hold right click or mouse button 4 to aim.

### Known limits

The native OpenBHD client and multiplayer are unsupported. Rendering the magnified view can reduce performance. Some effects may be absent inside the lens. To revert, return to the original installation.

[Screenshots and test coverage](https://github.com/OpenBHD/OpenBHD-Weapons#readme)

### Verify the download

Compare the package with `SHA256SUMS`. To verify its GitHub provenance, replace `FILE` with the downloaded filename.

```sh
gh attestation verify FILE --repo OpenBHD/OpenBHD-Weapons
```
