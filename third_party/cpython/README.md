# CPython, as Kohaku MCP for Adobe InDesign carries it

Kohaku MCP for Adobe InDesign runs Python scripts inside InDesign with a CPython of its own. This folder says which CPython that is and
fetches it. The CPython itself is **not** in the repository.

## What it is

python.org's **Windows embeddable package (64-bit)** of CPython 3.14.10 - `python-3.14.10-embed-amd64.zip`, exactly as
python.org publishes it.

- Nothing in it is edited and nothing is removed. Moving to a newer CPython is replacing the folder.
- The Python installed on a PC is never used: not for building the plug-in, not for running scripts.
- Its license is in the package (`LICENSE.txt`, the PSF License Agreement and the licenses of what CPython bundles); the
  plug-in's `THIRD-PARTY-NOTICES.txt` points to it.

## Fetching it

```
powershell -File third_party\cpython\fetch.ps1
powershell -File third_party\cpython\fetch.ps1 -Deploy <the folder the .pln is in>
```

The script downloads the zip (once, to `download\`), refuses it unless its size and SHA-256 are the ones pinned in the
script, and unpacks it to `embed\`. With `-Deploy` it mirrors `embed\` to `<folder>\KohakuMCPforInDesign-python` - the folder
the plug-in looks for, next to `KohakuMCPforInDesign.pln`. `download\` and `embed\` are ignored by git.

## Moving to another version

Change three lines at the top of `fetch.ps1`: `$Version`, `$Size` and `$Sha256`. The release's page on python.org
(`https://www.python.org/downloads/release/python-XYZ/`, the row "Windows embeddable package (64-bit)") is where the file and
its size are listed; the SHA-256 is the one of a download you have reason to trust (`Get-FileHash -Algorithm SHA256`), compared
with what the page lists when it lists one. Nothing in the C++ names a version: the plug-in takes whichever `python3NN.dll` the
folder holds and calls only functions of CPython's Stable ABI by name.
