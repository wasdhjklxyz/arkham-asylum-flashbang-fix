# Batman: Arkham Asylum Flashbang Fix

Toggling detective mode flashbangs you (formerly known as baadmff). This
removes the flash (which makes the game playable imo).

Fixes the bright white screen flash when you toggle detective mode (or use scan
mode) in Batman: Arkham Asylum Game of the Year Edition on PC. It patches one
function in `BmGame.u`, runs in your browser or as a small CLI (`aaff`), keeps a
`BmGame.u.bak` backup, and is easy to undo. Tested on the Steam GOTY Edition
only. Not medical advice: it removes this one effect and nothing else.

| Before | After |
| --- | --- |
| ![before: screen flashes white entering detective mode](docs/before.gif) | ![after: straight into detective mode, no flash](docs/after.gif) |

## Fix it

**[Open the fixer](https://arkhamasylumflashbangfix.com/)**

1. In Steam, right-click **Batman: Arkham Asylum GOTY Edition** → **Manage** →
   **Browse local files**, then go to **BmGame** → **CookedPC**.
2. Drag **BmGame.u** onto the page.
3. Download the fixed file. In **CookedPC**, rename the original to
   **BmGame.u.bak** (your backup), then put the download there as **BmGame.u**.

Nothing gets uploaded. The patch runs inside your browser and you get the file
back as a download. Nothing to install, no sus exe.

## Undo

Delete the fixed **BmGame.u** and rename **BmGame.u.bak** back to
**BmGame.u**. Or let Steam do it: **Properties** → **Installed Files** →
**Verify integrity of game files**. Verifying later undoes the fix too, so
just run it again if that happens.

## FAQ

**Which versions work?** The Steam GOTY Edition. Anything else is untested.
The fixer refuses files it doesn't recognize instead of guessing, so the worst
case is an error message, not a broken game. If you try another store or
edition, the fixer shows the file size and SHA-256 when it refuses; please send
a [compatibility
report](https://github.com/wasdhjklxyz/arkham-asylum-flashbang-fix/issues/new?template=compatibility-report.yml).

**Why is the new file bigger?** The original is compressed (~60 MB). The fixed
one is stored uncompressed (~100 MB). The game loads both just fine.

**Steam Deck / Linux?** Same steps. Or build the CLI (below) and run
`./aaff path/to/BmGame.u`, which keeps a `BmGame.u.bak` for you.

**Anything else change?** Scan mode (riddles, beetle things) used
the same flash, so that's gone too. Nothing else noticed so far. If you spot
something, open an issue.

## How it works

Detective mode fades the flash in and out through
`RViewPostProcess.SetValForScalarTwo(float Val)`, which just does
`ScalarTwoVal = Val`. The fix rewrites that one UnrealScript assignment to
`ScalarTwoVal = 0.0`. It's 5 bytes of bytecode: `EX_LocalVariable Val` becomes
`EX_FloatConst 0.0`.

To get there, the fixer:

1. Parses the UE3 package summary (version 576, licensee 21)
2. Decompresses the LZO chunks, giving the same result as [Gildor's
   `decompress.exe`](https://www.gildor.org/downloads)
3. Finds the 18-byte function body (exactly one match, or it refuses), patches
   it, and writes the package back uncompressed

## Build

```sh
nix develop
make release    # ./aaff, CLI
make debug      # ASan + UBSan, verbose logs
make web        # build/web, the site
```

The site is built by CI from the tagged source (`nix build .#web`), and the
deploy log prints each file's sha256. Build it yourself and compare.

## License

GPL-2.0. Uses [miniLZO](http://www.oberhumer.com/opensource/lzo/)
(GPL-2.0+, Markus F.X.J. Oberhumer). Not affiliated with Rocksteady or Warner
Bros.
