# Security

Report security problems [privately](https://github.com/OpenBHD/OpenBHD-Weapons/security/advisories/new) or email openbhd@fastmail.com. Include the version and steps to reproduce. Leave out game files and private profile data.

Run the installer as a normal user. Use a trusted game installation. To verify a release with GitHub CLI and the checksum downloaded alongside it, use the following commands.

```sh
gh attestation verify OpenBHD-Weapons.zip --repo OpenBHD/OpenBHD-Weapons
sha256sum -c SHA256SUMS
```
