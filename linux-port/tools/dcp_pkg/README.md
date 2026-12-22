# dcp_pkg

Unpacks the player's own PS4 fake package (fPKG) into a game folder, so the dump does not have to be extracted by hand.

```
dcp_pkg info    <game.pkg>
dcp_pkg extract <game.pkg> <out folder>     # prints "progress <done> <total>" lines
```

Only fake packages (image key index 3) can be unpacked; packages encrypted for a console are refused. Nothing from the
game is stored in this repository.

## Licence

`pkg_extract.*` is taken from the odin-sphere-mac launcher, where it derives from shadPS4's removed `pkg.cpp`,
`pfs.h` and `pkg_type.cpp` (copyright shadPS4 Emulator Project, GPL-2.0-or-later; the licence text is in
`LICENSE-GPL-2.0.txt`). `crypto.h` and `utf8.h` come from
the same launcher and are linked into it, so they are treated as part of the GPL program. `crypto_mbedtls.cpp` (Mbed TLS in place of
shadPS4's Crypto++; it replaced the launcher's OpenSSL version) is this fork's and is part of the GPL program too. `main.cpp` and this README
are this fork's (MIT).

This is the only GPL code in the repository, so it is built as its own program and **run as a process**, never linked
into another target and never copied into a change meant for upstream OpenCrown PC (whose code has no open licence).
Mbed TLS (used under its GPL-2.0-or-later option) is fetched and built by CMake with the rest and linked statically, so neither
the app nor a build from source needs OpenSSL, and `dcp_pkg` follows the build's macOS deployment target. The only other program
that links `crypto_mbedtls.cpp` is its own test, `tests/test_dcp_pkg_crypto.cpp` (published vectors), which is not shipped.
