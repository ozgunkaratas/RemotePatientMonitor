# Setting up VS Code

This guide sets up Visual Studio Code so you can read and edit the whole
repository in one window, with working IntelliSense for both the firmware and
the gateway:

- In `firmware/`: Go to Definition into the AVR headers (`<avr/io.h>`,
  `<util/atomic.h>`), real register names such as `PORTB` and `TCCR1B`, and
  macros such as `ISR()` and `ATOMIC_BLOCK`.
- In `gateway/` and `protocol/`: normal C++20 and C11 IntelliSense with your
  computer's own compiler.
- New files work right away. You never switch configurations or rerun anything.

**Time:** about 10 minutes.

This is an editor setup only. It does not change how anything is built: the
firmware is still built with `make` in WSL or on the Pi (see
[GETTING_STARTED.md](GETTING_STARTED.md), steps 3.7 and 4.5).

## 1. Why there is a setup step

This repository uses two compilers. The firmware is compiled by **avr-gcc** for
the Arduino Mega, and its headers come from **avr-libc**. The gateway is C++20,
compiled for your PC or the Pi. VS Code's C/C++ extension normally applies one
compiler setting to every file in the folder you open, so one of the two would
always show "cannot open source file" errors.

The repository ships two pieces that fix this:

| File | What it does |
|---|---|
| `.vscode/c_cpp_properties.json` | Default for every file: your computer's own compiler (MSVC on Windows, gcc on Linux) |
| `tools/vscode-avr-intellisense/` | A small local VS Code extension that switches firmware files to avr-gcc |

The extension decides for each file you open:

```mermaid
flowchart TD
    A[You open a file] --> B{Is there a Makefile with<br/>CC := avr-gcc in this folder<br/>or a folder above it?}
    B -- Yes: firmware --> C[avr-gcc<br/>MCU, F_CPU, -std and -I<br/>read from that Makefile]
    B -- No: everything else --> D[Your computer's compiler<br/>from .vscode/c_cpp_properties.json]
```

## 2. What you need

| What | Why |
|---|---|
| VS Code | The editor |
| The C/C++ extension (`ms-vscode.cpptools`) | IntelliSense |
| A C++ compiler for your computer | Headers for the gateway. Windows: Visual Studio 2022 or newer (or its Build Tools) with the "Desktop development with C++" workload. Linux: `g++` |
| avr-gcc and avr-libc | Headers for the firmware (step 3.2) |
| Python 3 | Only to package the helper extension (step 3.3) |

## 3. Windows

Run the commands in **PowerShell**, in the repository root.

### 3.1 Install the C/C++ extension (once)

```powershell
code --install-extension ms-vscode.cpptools
```

### 3.2 Install avr-gcc and avr-libc for the editor (once)

The easiest Windows copy comes with the Arduino AVR core, through the Arduino
command line tool. You do not need the Arduino IDE.

```powershell
winget install --id ArduinoSA.CLI -e
```

Open a **new** PowerShell window so `arduino-cli` is on your PATH, then:

```powershell
arduino-cli core update-index
arduino-cli core install arduino:avr
```

The last lines should read (version numbers may differ):

```
arduino:avr-gcc@7.3.0-atmel3.6.1-arduino7 installed
...
Platform arduino:avr@1.8.8 installed
```

The compiler lands in
`%LOCALAPPDATA%\Arduino15\packages\arduino\tools\avr-gcc\`. The helper extension
finds it there by itself.

### 3.3 Install the helper extension (once)

```powershell
python tools\vscode-avr-intellisense\package_vsix.py
code --install-extension tools\vscode-avr-intellisense\build\avr-intellisense.vsix
```

Expected output:

```
...\tools\vscode-avr-intellisense\build\avr-intellisense.vsix
Installing extensions...
Extension 'avr-intellisense.vsix' was successfully installed.
```

The extension now shows up in VS Code's Extensions view as **RPM AVR
IntelliSense**. The `build/` folder is ignored by git.

### 3.4 Open the repository root

Use **File > Open Folder** and pick the **repository root**, the folder that
contains `README.md`. Do not open a subfolder such as `firmware/mega` on its
own: the settings live in the root's `.vscode/` folder.

If VS Code was already open, run **Developer: Reload Window** from the Command
Palette (Ctrl+Shift+P).

### 3.5 Check that it works

1. Open `firmware/mega/src/tick.c`. There are no red squiggles. Ctrl+click
   `<avr/io.h>` and the avr-libc header opens. Hover over `TCCR1B` and you see
   its definition.
2. Open `gateway/src/main.cpp`. There are no include errors. Ctrl+click
   `<string>` and the C++ standard library header opens.
3. Optional: create `firmware/mega/src/scratch.c` containing
   `#include <avr/io.h>`. It shows no error, without any further step. Delete
   it afterwards.

## 4. Linux, or VS Code connected to WSL

Same steps, with two differences:

- **Step 3.2:** install the AVR tools from your package manager. The helper
  extension finds `avr-gcc` on your PATH.

  ```bash
  sudo apt install gcc-avr avr-libc
  ```

- **Step 3.3:** use `python3` and forward slashes. If you opened the repository
  through VS Code's WSL extension, run both commands in that window's terminal,
  so the extension installs on the WSL side where it runs.

## 5. How it works

This section is for people who change the setup.

- **Which files count as firmware:** files that have a `Makefile` setting
  `CC := avr-gcc` in their folder or a folder above (up to the folder you
  opened). Today that is `firmware/mega/`. A future board with its own avr-gcc
  Makefile is covered with no change.
- **Which flags they get:** from that Makefile. `MCU` becomes `-mmcu=...`,
  `F_CPU` becomes a define, and `-std=...` and every `-I` path are copied over.
  The Makefile's folder and its `src/` folder are on the include path too. When
  you edit the Makefile, IntelliSense updates by itself.
- **Every other file** gets the settings in `.vscode/c_cpp_properties.json`.
  Your computer's compiler is the default on purpose: if anything is wrong
  with the AVR side, only the firmware loses IntelliSense, never the gateway.
- **Where it finds avr-gcc**, in this order: the `rpmAvr.compilerPath` setting,
  then the newest Arduino AVR core, then your PATH.
- **Changing the extension:** edit `tools/vscode-avr-intellisense/extension.js`,
  then run step 3.3 again with `--force` added to the install command.

The editor's AVR compiler can be a different version from the build's. Arduino's
is avr-gcc 7.3; Ubuntu's can be much newer. So `make` may report a warning that
the editor did not show. The build in WSL or on the Pi is the reference.

## 6. Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| `cannot open source file "avr/io.h"` in a firmware file | Helper extension not installed, or avr-gcc not found | Check the Extensions view for **RPM AVR IntelliSense** (step 3.3). If VS Code shows "avr-gcc not found", do step 3.2. Then reload the window |
| `cannot open source file "string"` in a gateway file | No C++ compiler for your computer | Windows: install Visual Studio or its Build Tools with "Desktop development with C++". Linux: `sudo apt install g++`. Then reload the window |
| Include errors everywhere | You opened a subfolder | Open the repository root (step 3.4) |
| avr-gcc is installed somewhere else | Not in the Arduino folder or on PATH | Set `rpmAvr.compilerPath` in VS Code settings to the full path of `avr-gcc` (or `avr-gcc.exe`) |
| The editor shows no error but `make` fails | The editor's avr-gcc is older than the build's (section 5) | Trust the build output |
