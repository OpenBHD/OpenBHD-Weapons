# Test coverage

The standalone installer was tested under Wine with a private X display and Team Sabre 1.4.0.20. It rejected an unrelated executable and refused an existing destination. SHA-256 checks on the original executable, configuration, profile and four PFF archives matched after conversion.

The verifier checked 130 changed members. The 56 model files gained 103,271 vertices including duplicates at hard edges. The other changes cover 43 texture sheets and 31 animation clips. The verifier checks index ranges, sight clearance, optic seams, animation endpoints and mip sizes.

The converted copy reached the main menu and Weapons Range South at 1024 by 768. A CAR-15 test covered aiming, lowering, firing and reloading. The CAR-15 screenshot comes from this run. The M16 and M21 screenshots show earlier range tests of the same mod before extraction into this repository.

## Reproduce

1. Create a player in a clean installation and exit. Use a separate test destination.
2. Run `OpenBHD-Weapons.exe GAME NEW_DIRECTORY` with Windows paths. Compare checksums on your source installation before and after.
3. From the source checkout run `python3 -B src/verify.py GAME NEW_DIRECTORY` with paths native to Python.
4. In the test copy only, the four loose `spbhd_00` members from your local `localres.pff` make the range available under Instant Action. Choose the CAR-15 and compare the sandbags through the sight against the surrounding view. Fire, lower the weapon, reload and aim again.

CI uses AddressSanitizer and UndefinedBehaviorSanitizer for texture bounds, atlas loading and animation offsets. It checks the catalog, sight definitions, executable flags, packaging and rejection of invalid inputs without game files. The folder picker opened and canceled successfully in Wine. Native Windows play, multiplayer, every aspect ratio and every weapon in the standalone build remain unverified. Reload timing follows the R key.
