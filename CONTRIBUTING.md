# Contributing

Build from the repository root on Linux with MinGW-w64. On Ubuntu 26.04 use the POSIX thread variants.

```sh
sudo apt install g++ g++-mingw-w64-i686-posix g++-mingw-w64-x86-64-posix python3-pil zip unzip wine wine64 xvfb xauth
CXX64=x86_64-w64-mingw32-g++-posix CXX32=i686-w64-mingw32-g++-posix sh build.sh
WINEPREFIX="$(mktemp -d)/wine" xvfb-run -a sh test.sh
sh package.sh
```

The x64 installer embeds an x86 Direct3D 8 library and four material tiles. The output in `dist` contains no converted game data. [Retail tests](docs/testing.md) require an owned installation.

Keep changes focused. Include the weapon, resolution and reproducible steps for sight changes. For rendering changes include matching views at rest and while aiming. Exclude game files, profiles and raw captures. Use short conventional commit messages.

Maintainers publish reviewed commits from master with a version tag such as `0.1.0`. A suffix such as `-rc.1` marks a prerelease. CI builds without write permissions. A separate job verifies the tag and ZIP, attests the archive and uploads the release.
