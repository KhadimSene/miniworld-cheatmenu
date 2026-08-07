# Zelvex v2.0

Qt6/C++ utility for MiniGameApp.exe. Frameless dark UI, multi-language (7 languages), memory patching via AOB scanning, shellcode injection through Keystone assembler, and a built-in item spawner.

---

## Features

| Tab | Cheats |
|---|---|
| **Player** | Noclip, Condition (Normal/Fly/Sprint), No Fall Damage, Fast Eat |
| **Teleport** | Position X/Y/Z editing, Random Teleport with saved locations |
| **Stats** | Health, MaxHealth, Hunger, MaxHunger, Stamina, MaxStamina |
| **Movement** | Air Jump, Swim in Air, Walk/Run/Crouch/Swim speed multipliers |
| **Combat** | Auto Click Left/Right, Force Spectator, Disable Spectator, Crash Host |
| **Vision** | Show Hitboxes, Night Vision |
| **Items** | Give Item spawner with categorized item database (500+ items) |

### Technical features

- AOB (Array of Bytes) pattern scanning with wildcard support
- Remote thread injection via `CreateRemoteThread`
- Keystone assembler for x86 inline shellcode
- Pointer chain resolution with multi-level offsets
- Cheat Engine `.CT` file parser (XML-based)
- PDB symbol resolution for function addresses
- Auto-refresh health checks and stale patch detection
- Teleport manager with save/load/delete
- 7 languages: English, Italiano, Chinese, Espanol, Russian, Turkce, Tieng Viet

---

## Architecture

```
Zelvex/
├── CMakeLists.txt              # Build config (Qt6, Keystone, static linking)
├── installer.iss               # Inno Setup installer script
├── build-dist.ps1              # One-click release build + deploy
├── copy-runtime-deps.ps1       # Recursive MinGW DLL bundler
├── verify-deps.ps1             # Dependency verification tool
├── resources.qrc               # Qt resource file (logo, README)
├── win32.rc                    # Windows resource (icon)
└── src/
    ├── main.cpp                # Entry point, sets up QApplication
    ├── mainwindow.h/.cpp       # Core UI: sidebar, tabs, cheat cards, injection logic
    ├── memory_manager.h/.cpp   # Process attach, memory read/write, AOB scan, patching
    ├── assembler.h/.cpp        # Keystone wrapper for x86 assembly
    ├── cheat_defs.h            # All 24 cheat definitions (AOB patterns, shellcode)
    ├── translations.h          # 7-language translation data
    ├── styles.h                # Full dark theme stylesheet
    ├── layout_config.h         # Tab and section layout definitions
    ├── item_database.h         # 500+ item definitions (Plant, Equipment, Weapon, Tool, Consumables)
    ├── loading_screen.h/.cpp   # Animated loading/splash screen
    ├── process_selector.h/.cpp # Process picker dialog
    ├── cheat_tree_widget.h/.cpp # Cheat Engine tree view widget
    ├── ct_parser.h/.cpp        # .CT file parser (Cheat Engine XML format)
    ├── cheat_entry.h           # Data model for parsed cheat entries
    └── images/
        ├── logo.png            # Application logo
        └── logo.ico            # Windows icon
```

---

## Dependencies

| Library | Version | Purpose |
|---|---|---|
| **Qt 6** | 6.11.1 | GUI framework (Core, Gui, Widgets, Network) |
| **Keystone** | 0.9.2 | x86 assembler engine for shellcode generation |
| **CMake** | 3.16+ | Build system |
| **Ninja** | any | Build backend (faster than make) |
| **MSYS2 UCRT64** | latest | MinGW-w64 toolchain (GCC, binutils) |
| **Inno Setup** | 6.7+ | Installer builder (optional, for packaging) |

### Runtime dependencies (bundled in release)

The installer packages all required DLLs so end users don't need MSYS2 or Qt installed:

- `Qt6Core.dll`, `Qt6Gui.dll`, `Qt6Widgets.dll`, `Qt6Network.dll`
- `libkeystone.dll`
- `libgcc_s_seh-1.dll`, `libstdc++-6.dll`, `libwinpthread-1.dll`
- `libfreetype-6.dll`, `libharfbuzz-0.dll`, `libpng16-16.dll`, `zlib1.dll`
- `libglib-2.0-0.dll`, `libgio-2.0-0.dll`, `libgobject-2.0-0.dll`
- `libicuuc78.dll`, `libicuin78.dll`, `libicudt78.dll`
- Platform plugins: `platforms/qwindows.dll`, `styles/qmodernwindowsstyle.dll`, `imageformats/*.dll`

---

## Prerequisites

### Windows

1. **Install MSYS2** from [msys2.org](https://www.msys2.org/)
   - Run the installer, pick `C:\msys64` as the install path (default)
   - After install, open the **MSYS2 UCRT64** terminal (not MSYS2 MSYS)

2. **Update the package database** (run inside UCRT64 terminal):

   ```bash
   pacman -Syu
   ```

   Close and reopen the terminal if prompted.

3. **Install the toolchain and required packages:**

   ```bash
   pacman -S mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
   pacman -S mingw-w64-ucrt-x86_64-qt6-base mingw-w64-ucrt-x86_64-qt6-tools
   pacman -S mingw-w64-ucrt-x86_64-keystone
   ```

   If you want to build an installer later, also install [Inno Setup 6](https://jrsoftware.org/isinfo.php) from their website.

4. **Add MSYS2 to your PATH** (optional but useful for building from PowerShell/cmd):

   Add `C:\msys64\ucrt64\bin` to your system PATH environment variable. This lets CMake find the MinGW compiler and tools without opening the UCRT64 terminal.

### What each package does

| Package | Why it's needed |
|---|---|
| `cmake` | Reads `CMakeLists.txt` and generates the build files |
| `ninja` | Runs the actual compilation (faster than make) |
| `qt6-base` | Qt6 Core, Gui, Widgets, Network — the GUI framework |
| `qt6-tools` | Provides `windeployqt` for bundling Qt DLLs in releases |
| `keystone` | Assembler engine used to generate x86 shellcode at runtime |

---

## Building from Source

### Quick build (command line only)

Open a **UCRT64 terminal** (or any terminal with `C:\msys64\ucrt64\bin` in PATH) and run:

```bash
cd /path/to/Zelvex
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

This produces `build/Zelvex.exe`. That's the executable. It won't have Qt DLLs bundled though — it only works on machines that have Qt installed or if you copy the DLLs alongside it.

### Full release build (with DLL bundling + installer)

From **PowerShell** (not the UCRT64 terminal), run:

```powershell
cd C:\Users\YourName\Documents\Zelvex
.\build-dist.ps1
```

This does everything in one go:

1. Runs `cmake` to configure and build in Release mode
2. Runs `windeployqt` to copy all Qt6 DLLs and plugins
3. Runs `copy-runtime-deps.ps1` to recursively bundle all transitive MinGW DLLs (libfreetype, libharfbuzz, libgcc, etc.)
4. Compiles the Inno Setup installer

**Outputs:**
- `build/dist/` — folder with `Zelvex.exe` + all DLLs (portable build, zip and send)
- `build/installer/ZelvexSetup-2.0.0.exe` — single-file installer

If you don't have Inno Setup, the script skips the installer step and just produces the portable `build/dist/` folder.

### Building from Visual Studio Code

If you use VS Code with the CMake Tools extension:

1. Open the Zelvex folder in VS Code
2. Press `Ctrl+Shift+P` → "CMake: Select Kit" → pick the UCRT64 kit
3. Press `Ctrl+Shift+P` → "CMake: Configure"
4. Press `Ctrl+Shift+P` → "CMake: Build"

Make sure `cmake`, `ninja`, and `g++` are all reachable from your PATH.

---

## Changing the Icon

The app icon is defined in two places:

- **`win32.rc`** — embeds the icon into the Windows executable (shows in taskbar, file explorer, Alt+Tab)
- **`resources.qrc`** — bundles `logo.png` for use inside the Qt UI

### To replace the icon

1. Replace `src/images/logo.ico` with your new `.ico` file
2. Replace `src/images/logo.png` with your new `.png` file
3. Rebuild

### Icon requirements

- **Format:** `.ico` for Windows icon, `.png` for in-app display
- **Resolution:** The `.ico` file should contain multiple sizes for proper display at all Windows scales. At minimum include **16x16**, **32x32**, **48x48**, and **256x256** pixel versions. Windows picks the right size automatically depending on context (taskbar, file explorer, desktop shortcut, etc.)
- **The `.png` used in the UI** (`logo.png`) should be at least **256x256** pixels to look sharp at any UI size
- If you only provide one size in the `.ico`, it will look blurry or pixelated when Windows tries to scale it

You can create multi-size `.ico` files using tools like [IcoFX](https://icofx.ro/), [GIMP](https://www.gimp.org/), or online converters.

---

## How It Works

### Memory Manager (`memory_manager.h/.cpp`)

The core of Zelvex. Opens a handle to `MiniGameApp.exe` via `OpenProcess` and provides:

- **Read/Write primitives** — `ReadProcessMemory`/`WriteProcessMemory` wrappers for float, int, short, byte, and raw byte arrays
- **AOB scanning** — scans module memory for byte patterns with wildcard (`??`) mask support. Results are cached in `m_aobCache` to avoid rescanning
- **Pointer resolution** — follows multi-level pointer chains: reads base address from a module, applies a sequence of offsets, returns the final address
- **Patch management** — backs up original bytes before patching, stores them in `m_patches`, and can restore all patches on detach
- **Remote allocation** — `VirtualAllocEx`/`VirtualFreeEx` for allocating executable memory in the target process
- **PDB symbol resolution** — uses DbgHelp to look up function addresses from PDB files (e.g., `libSandboxEngine.SandBoxManager::sendToHost`)
- **Export resolution** — falls back to `GetProcAddress` for DLL exports when PDB lookup fails

Target is always 32-bit (WoW64), even though Zelvex itself is 64-bit. Cross-bitness injection is handled by the injection logic in `mainwindow.cpp`.

### Assembler (`assembler.h/.cpp`)

Thin wrapper around the Keystone engine. Opens in `KS_ARCH_X86` / `KS_MODE_32` mode. Used in two places:

1. **Shellcode generation** — `buildShellcode()` takes multi-line assembly (with labels like `XY:`, `end:`, `jmp return`) and produces position-independent x86 shellcode. The two-pass assembler resolves forward references by first assembling with placeholder addresses, then patching label offsets in the second pass.

2. **Single-line assembly** — `assembleOneLine()` compiles individual instructions, used for injecting `call` and `push` instructions at specific addresses.

### Cheat Types (`cheat_defs.h`)

Each cheat is a `CheatDef` struct. There are 6 injection types:

| Type | Mechanism |
|---|---|
| `TOGGLE_AOB_DB` | AOB scan → direct byte patch (e.g., `74` → `90 90` to disable a jump) |
| `TOGGLE_AOB_JMP` | AOB scan → jump redirect to allocated shellcode → jump back |
| `TOGGLE_THREAD` | Spawns a remote thread running shellcode in the target process |
| `TOGGLE_RANDOM_TP` | Timer-based random coordinate teleport |
| `INPUT_FLOAT` / `INPUT_INT` | Pointer chain → direct memory write of user-supplied value |
| `ACTION_GIVE_ITEM` | Resolves `sendToHost` via PDB, calls it with item ID and quantity |

### Shellcode Injection (`mainwindow.cpp`)

When a toggle is activated:

1. AOB scan finds the target instruction in the game's memory
2. Original bytes are backed up
3. New memory is allocated via `VirtualAllocEx` in the target
4. Shellcode is assembled by Keystone and written to the remote allocation
5. The original instruction is overwritten with a `jmp` to the shellcode
6. The shellcode runs the cheat logic and jumps back to the original instruction

For `TOGGLE_THREAD` type, a `CreateRemoteThread` call is used instead of overwriting instructions.

### Item Spawner (`item_database.h` + `mainwindow.cpp`)

The `giveItem()` function:

1. Resolves `SandBoxManager::sendToHost` — first tries PDB lookup, then falls back to DLL export
2. Builds a push/call sequence that passes the item ID and quantity to the game's internal item sending function
3. Assembles and injects it as a one-shot remote thread
4. The item appears in the host's inventory

The item database contains 500+ items across 5 categories (Plant, Equipment, Weapon, Tool, Consumables).

---

## UI Framework

### Frameless Window

`MainWindow` overrides `nativeEvent` to handle `WM_NCCALCSIZE` and `WM_NCHITTEST` for a custom frameless window. The title bar is replaced with a custom header widget containing window control buttons (minimize, close) and a sidebar toggle.

### Sidebar

Collapsible sidebar (64px collapsed / 220px expanded) with animated width transition via `QPropertyAnimation`. Tabs are rendered as buttons with icon + label, highlighted with a blue left border when active.

### Cheat Cards

Each cheat is rendered as a card (`QWidget#cheatCard`) with gradient background and hover effect. Three card types:

- **Toggle cards** — `SwitchButton` (custom `QAbstractButton` subclass) with animated hover state
- **Action cards** — `QPushButton` for one-shot operations
- **Input cards** — `QLineEdit` with monospace font for numeric values

### Loading Screen

Splash screen (`LoadingScreen`) shown during attach. Progress bar fills as each initialization stage completes (process detection, handle open, module enumeration, AOB pre-scan).

---

## Language System

`translations.h` contains a `std::array<LangData, 7>` with all UI strings, cheat names, descriptions, tab labels, and section headers for each language. Translation is done at runtime — switching language rebuilds all visible text without restarting.

The `Language` enum maps indices 0-6 to English, Italiano, Chinese, Espanol, Russian, Turkce, and Tieng Viet.

---

## Installer

`installer.iss` is an [Inno Setup](https://jrsoftware.org/isinfo.php) script that:

- Installs to `Program Files\Zelvex`
- Creates Start Menu entry and optional desktop shortcut
- Bundles all Qt6, MinGW, and Keystone DLLs
- Provides an uninstaller via Windows Settings

Compile with: `iscc installer.iss` (or use `build-dist.ps1`).

---

## Distribution Scripts

| Script | Purpose |
|---|---|
| `build-dist.ps1` | Full pipeline: configure → build → windeployqt → bundle deps → Inno Setup |
| `copy-runtime-deps.ps1` | Recursively finds and copies all transitive MinGW DLLs that Qt/Keystone depend on |
| `verify-deps.ps1` | Scans every DLL in the dist folder and reports any missing dependencies |

These scripts are PowerShell and require the MSYS2 UCRT64 bin directory in PATH.

---

## Adding New Cheats

1. Define the cheat in `cheat_defs.h` inside `buildCheatDefs()`:

```cpp
cheats.append({ UNIQUE_ID, "Cheat Name", "tab_name", "Description",
    CheatType::TOGGLE_AOB_DB, "libSandboxEngine.dll",
    "AA BB CC ?? DD EE", 0, "FF FF" });
```

2. Add translations in `translations.h` for all 7 languages
3. Add the cheat ID to the appropriate tab in `layout_config.h`
4. Rebuild

---

## Known Limitations

- Target must be 32-bit (MiniGameApp.exe is WoW64)
- Terrain Editor and Item Giver are in beta/unstable
- AOB patterns are version-specific — game updates can break them
- Cross-bitness injection requires careful address handling

---

## Disclaimer

This tool is for educational and research purposes. All memory manipulation functions were tested on MiniGameApp.exe. Use at your own risk.

---

## License

Private project. All rights reserved.
