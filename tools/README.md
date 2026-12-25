# Build tools

Needs Python 3, clang, lld and llvm. On a Mac: `brew install llvm lld`. On Linux: `sudo apt install clang lld llvm`. No Windows CE SDK.

| Tool | What it does |
|---|---|
| `build_all.sh` | Builds every car program into `build/` |
| `mkpe.py` | Builds one Windows CE ARM program (`.EXE`) from one C file |
| `mkdll.py` | The same for a driver (`.DLL`) |
| `make_adbkey.py` | Makes your own private key for the USB link. Needs `pip install cryptography` |

```
python3 tools/mkpe.py OUT.EXE source.c CreateFileW ReadFile ...
```
After the source file, list the Windows functions the program uses. It calls them through `IAT[]` in the same order.

To send programs to the car over Wi-Fi, use [`hgcar.py`](https://github.com/Suoliman/WindowsCE-car-mod/tree/main/tools) from the first project, or Claude through the [relay](../relay).
