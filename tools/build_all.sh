#!/bin/sh
# Builds every car program in this repo into build/. Needs python3, clang, lld and llvm.
set -e
cd "$(dirname "$0")/.."; R=$PWD; mkdir -p build; cd build
exe(){ o=$1; s=$2; shift 2; python3 "$R/tools/mkpe.py" "$o" "$R/$s" "$@"; }

OPT=-Os; export OPT
exe VNCV.EXE apps/vnc-viewer/vncv.c CreateWindowExW RegisterClassW DefWindowProcW ShowWindow SetWindowPos GetDC ReleaseDC BeginPaint EndPaint CreateCompatibleDC CreateDIBSection SelectObject BitBlt PeekMessageW DispatchMessageW Sleep CreateMutexW GetLastError LoadLibraryW GetProcAddressW GetTickCount CreateFileW WriteFile CloseHandle SetFilePointer SetForegroundWindow ReadFile
exe CPAUDIO.EXE apps/cable-audio/cpaudio.c CreateFileW WriteFile CloseHandle Sleep GetTickCount LoadLibraryW GetProcAddressW CreateMutexW GetLastError GetFileAttributesW waveOutOpen waveOutPrepareHeader waveOutWrite waveOutUnprepareHeader waveOutClose waveOutReset
exe WTONE.EXE apps/cable-audio/wtone.c CreateFileW WriteFile CloseHandle Sleep GetTickCount waveOutGetNumDevs waveOutGetDevCaps waveOutGetVolume waveOutOpen waveOutPrepareHeader waveOutWrite waveOutUnprepareHeader waveOutClose waveOutReset
OPT=-O2
exe HV.EXE apps/h264-viewer/hv.c CreateWindowExW RegisterClassW DefWindowProcW ShowWindow GetDC ReleaseDC BeginPaint EndPaint CreateCompatibleDC CreateDIBSection SelectObject BitBlt PeekMessageW DispatchMessageW Sleep CreateMutexW GetLastError LoadLibraryW GetProcAddressW GetTickCount CreateFileW WriteFile CloseHandle SetFilePointer SetForegroundWindow DeviceIoControl GlobalMemoryStatus
exe DSPINFO.EXE apps/h264-viewer/dspinfo.c CreateFileW WriteFile CloseHandle DeviceIoControl GetLastError
exe REGLINK.EXE apps/usb-link/reglink.c RegCreateKeyExW RegSetValueExW RegCloseKey RegFlushKey RegDeleteKeyW CreateFileW WriteFile CloseHandle
exe ULTEST.EXE apps/usb-link/ultest.c LoadLibraryW GetProcAddressW Sleep CreateFileW WriteFile CloseHandle

if [ -f "$R/apps/usb-link/adbkey.h" ]; then
  python3 "$R/tools/mkdll.py" USBLINK.DLL "$R/apps/usb-link/usblink.c" --exports LinkSelfTest,USBDeviceAttach,USBInstallDriver,USBUnInstallDriver CreateThread Sleep CreateFileW WriteFile CloseHandle SetFilePointer GetTickCount LoadLibraryW GetProcAddressW InitializeCriticalSection EnterCriticalSection LeaveCriticalSection CreateDirectoryW RemoveDirectoryW ReadFile GetLastError DeleteFileW MoveFileW
else
  echo "USBLINK.DLL skipped: make your own key first with  python3 tools/make_adbkey.py apps/usb-link/adbkey.h"
fi
rm -f t.o t.elf t.bin t.ld d.o d.elf d.bin d.ld
echo; ls -l
