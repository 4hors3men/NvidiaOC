# NVIDIA OC

<img src="src/logo-final.png" alt="NVIDIA OC logo" width="128">

**NVIDIA OC 1.3.13** — an overclocking application for NVIDIA GPUs, written in C++17/Win32 for Windows 10/11 x64.

## What it is

NVIDIA OC lets you adjust clocks, clock locks, power limit, and fan control on your graphics card, and monitor clocks, temperatures, power draw, and offsets in real time — all in a single window, without relying on another overclocking program.

It is built for people who tune their own GPU and want the settings to stay as they left them: closing the application does not reset anything on the card, and only the **Reset GPU** button restores the defaults. The field values can be saved per GPU and restored the next time you open the app, and the fan curve keeps running while the application is open (it can sit minimized in the tray).

## Features

- **Overclocking:** Core Clock Offset, Lock Core Clock, Memory Clock Offset, Lock Memory Clock, and Power Limit, applied per GPU (identified by UUID).
- **Monitoring:** core and memory clocks, GPU and VRAM temperatures, fan speed, power draw and power limit, current offsets.
- **Simple fan:** Init, Min, and Max, with thermal protection (100% from 85 °C).
- **Advanced fan:** five-point curve (temperature × percentage), with its own window and preview chart.
- **V/F curve:** voltage/frequency curve editor (add-on `vf_curve.dll`).
- **Profiles:** save and load settings as JSON, per GPU.
- **Remember field values on exit:** the field values, selected GPU, fan mode, and curve are saved per GPU and restored when the app opens.
- **Language:** Brazilian Portuguese and English, switchable instantly with the flag button (Alt+I); the choice is saved.
- **Dark theme:** persistent (Ctrl+T).
- **Start with Windows:** option to launch the application when the system starts.
- **Tray:** minimizing or pressing ESC sends the app to the tray; clicking the icon restores it, right-clicking offers Open/Exit. The X closes the application.
- **Multiple GPUs:** discovery combines `nvidia-smi` and NVML by UUID.

## Requirements

- Windows 10/11 x64.
- NVIDIA driver installed.
- The executable requests administrator privileges when it opens.

## How to use

1. Extract the package and open `dist\NvidiaOC.exe`.
2. Select the GPU in the **NVIDIA device** dropdown (use **Refresh** if the card does not show up).
3. Fill in only the parameters you want to change. Empty fields do not change their control. Zero is valid for offsets, but not for locks or power limit.
4. Click **Apply** to validate and apply. Commands use the UUID of the selected GPU.
5. Watch the readings under **Current readings** and the log at the bottom of the window.

To try the interface without a real GPU, run `dist\Demonstracao.bat`: no settings are sent to a real GPU.

### Important rules

- **Memory Clock Offset:** the value sent to the driver is the entered value divided by 2. Example: entered `2000`, sent `1000`. Odd values lose the fraction toward zero (`2001 → 1000`). The input field keeps showing the entered value, and the **Effective Memory Offset** reading shows the actual value queried from the driver.
- **Closing does not reset the GPU:** closing the window, pressing ESC, or killing the process sends no reset commands. Clocks, offsets, power limit, and the last applied fan percentage stay on the driver. Only the **Reset GPU** button requests a restore.
- **No automatic re-apply on open:** the application does not apply overclock settings by itself at startup. Apply them again if you want them.
- **The fan curve needs the application running:** when you close it, temperature tracking stops and the last requested fan speed remains. To keep the dynamic curve and thermal protection, leave the application open (it can be minimized).
- **Apply gradually and watch the temperatures:** overclocking increases power draw and temperature. If anything becomes unstable, use **Reset GPU** to restore the defaults.

### Simple fan

Fill in Init, Min, and Max together, or leave all three empty to leave fan control unchanged. `Min <= Init <= Max` must hold.

- Init: percentage applied initially.
- Up to 40 °C: Min.
- From 40 to 80 °C: linear interpolation between Min and Max.
- From 80 to just under 85 °C: Max.
- From 85 °C: requests 100%, regardless of the chosen maximum.

### Advanced fan — five points

1. Click **Advanced settings...**.
2. For each of the five points, enter the target temperature and the fan percentage. You can type in the fields or turn the knobs with the mouse; the mouse wheel and arrow keys adjust one unit, Page Up/Page Down adjust five, Home/End jump to the limits.
3. Click **OK** to confirm the edit. Cancel, ESC, or closing that window discards the edits made in it.
4. Select **Advanced** in the fan mode dropdown and click **Apply** in the main window.

Temperatures must increase, with no duplicates, between 20 and 85 °C. Percentages stay between 0 and 100% and must not decrease across the following points. The curve interpolates linearly between neighboring points. Below the first point it uses that point's percentage; above the last point it uses the final percentage. Protection requests 100% from 85 °C.

Confirming the curve window or changing the dropdown does not change the hardware immediately. You need to click Apply. Until then, a previously applied curve stays active.

### Buttons

| Button | What it does |
|---|---|
| Apply | Validates and applies the filled-in fields. |
| Reset GPU | Zeroes the handled offsets, releases locks, restores the default power limit, and returns the fans to automatic mode. It does not restart the hardware or run `nvidia-smi --gpu-reset`. |
| Clear Values | Clears the main fields without undoing the applied overclock. |
| Save | Exports the field values to JSON. |
| Load | Fills the fields from a profile, without applying automatically. |
| Refresh | Searches for the devices again. |

### Shortcuts

| Shortcut | Action |
|---|---|
| F1 | About |
| Alt+U | Refresh |
| Alt+A | Apply |
| Alt+R | Reset GPU |
| Alt+L | Clear Values |
| Alt+S | Save |
| Alt+O | Load |
| Alt+F | Advanced settings |
| Alt+V | V/F Curve (add-on) |
| Alt+I | Language |
| Ctrl+T | Dark theme |
| ESC | Minimize to tray |

### Profiles

- **Save** exports the field values to JSON; **Load** fills the fields from a profile, without applying automatically. Review the values before clicking Apply.
- Profiles from version 1.0.0 are still accepted. The new format is `schema_version: 2`.
- A profile tied to a missing GPU is not silently loaded onto another GPU. To reuse it, edit `gpu_uuid` to empty and select the desired card.

### Start with Windows

The **Start with Windows** option, below "Remember field values on exit", registers the application to launch when the system starts. It uses the per-user key `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`, value `NvidiaOC`, pointing to the current executable.

The preference is saved in `settings.json` (`start_with_windows`), independently of the remember-values option, and defaults to off. At startup, the Windows registry is what counts: if the program was moved to another folder, the entry is corrected to the current executable; if startup was disabled in Task Manager, the option opens unchecked and is not re-enabled by itself.

## Settings and files

- Settings: `%LOCALAPPDATA%\CaioFonseca\NvidiaOC\settings.json`.
- Log: `%LOCALAPPDATA%\CaioFonseca\NvidiaOC\application.log`.
- In demo mode, the files are `demo-settings.json` and `demo.log`, kept separate from real mode.

The remember-values option saves the field values per GPU (identified by UUID), including empty fields, zero, and unfinished entries. The fields are saved even without clicking Apply. When the option is unchecked, the saved values are removed and the next launch starts with empty fields.

## Building

Install CMake and Visual Studio 2022 Build Tools with Desktop development with C++ and the Windows SDK, then run `build_windows.bat`:

```bat
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The build does not remove settings or profiles. Running this build may require the Visual C++ Redistributable x64.

## Tests

```bat
ctest --test-dir build -C Release --output-on-failure
```

**107 checks pass**, including per-GPU persistence, incomplete/empty fields, unchecking the preference, positive/negative memory conversion, profile migration, five points, interpolation, sensor loss, restore, and persistence of the Start with Windows option.

## Known limitations

- **Hotspot stays N/A:** this backend has no documented source for that sensor on common GeForce cards. The core reading is not used as a substitute. Other unavailable readings also show N/A.
- Whether each function is accepted depends on the card model and driver; offsets and fans use the driver's official NVML, locks and power limit use `nvidia-smi`.
- Windows/driver restarts or another program may change the settings; the application does not write settings to the firmware.

## Project files

| File | Responsibility |
|---|---|
| `src/main.cpp` | Main window, worker, selection, loading, and saving. |
| `src/settings.hpp` | Persistence of language, per-GPU drafts, and migration of old settings. |
| `src/i18n.hpp` | PT-BR/English catalog and message translation. |
| `src/language_ui.hpp` | Translation of controls and drawing of the flags. |
| `src/fan_dialog.hpp` | Advanced window, rotary knobs, chart, and edit sizing. |
| `src/model.hpp` | Validation, profiles, memory conversion, and curve interpolation. |
| `src/engine.hpp` | Applying, restoring, and tracking the curves. |
| `src/windows_backend.hpp` | nvidia-smi, NVML, and the demo backend. |
| `tests/core_tests.cpp` | Tests with a simulated backend and injected failures. |

## References

- [nvidia-smi](https://docs.nvidia.com/deploy/nvidia-smi/index.html)
- [NVML Device Commands](https://docs.nvidia.com/deploy/nvml-api/group__nvmlDeviceCommands.html)
- [NVML Device Queries](https://docs.nvidia.com/deploy/nvml-api/group__nvmlDeviceQueries.html)
- Included headers: NVML 13.0.39 and nlohmann/json 3.11.3. Licenses and notices in `THIRD_PARTY_NOTICES.txt`.

## Rights

Copyright© Caio Fonseca — All rights reserved.
