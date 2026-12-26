# BBD Delay 2

![BBD Delay 2 User Interface](docs/screenshot.png)

---

An analog Bucket-Brigade Device (BBD) delay audio plugin inspired by the classic Boss DM-2.

It emulates the 4096-stage MN3005 BBD signal path with an NE570-style syllabic compander (2:1 compression before the delay line, 1:2 expansion after), 4th-order Sallen-Key anti-aliasing and reconstruction low-pass filters, subtle asymmetrical BBD saturation, cubic Hermite interpolation for smooth analog pitch glides when sweeping delay time, a 90 Hz feedback high-pass filter, and musical self-oscillation at high feedback settings.

## Controls

- **REPEAT RATE**: Delay time from 20 ms to 300 ms with analog RC-smoothed pitch glide.
- **ECHO**: Feedback amount from a single slapback repeat up to analog self-oscillation.
- **INTENSITY**: Wet echo level blended additively with the dry signal.
- **LED**: Clickable bypass toggle with click-free crossfade.

## Formats

- VST3 (Linux, macOS, Windows)
- LV2 (Linux, macOS, Windows)
- AU (macOS)
- Standalone (Linux, macOS, Windows)

## Downloads & Installation

Prebuilt binaries for **Linux (`x86_64`)**, **macOS (Universal `arm64` + `x86_64`, macOS 11+)**, and **Windows (`x86_64`)** are available on the [Releases](https://github.com/HagenBarz/BBD-Delay-2/releases) page as `.zip` archives with matching `.sha256` checksum files.

### Linux (`x86_64`)

```bash
unzip BBD-Delay-2-vX.Y.Z-linux-x86_64.zip
cd BBD-Delay-2-vX.Y.Z-linux-x86_64
./install.sh
```

Supports `--vst3-only`, `--lv2-only`, `--uninstall`, and `sudo ./install.sh --system`.

Manual plugin folders:
- **VST3:** `~/.vst3/Haba the Jut/`
- **LV2:** `~/.lv2/`
- **Standalone:** `~/.local/bin/BBD Delay 2`

### macOS (Universal `arm64` + `x86_64`)

```bash
unzip BBD-Delay-2-vX.Y.Z-macos-universal.zip
cd BBD-Delay-2-vX.Y.Z-macos-universal
./install.sh
```

Release builds are ad-hoc signed (not Apple-notarized); `./install.sh` automatically clears `com.apple.quarantine`. Use `./install.sh --uninstall` to remove.

Manual plugin folders:
- **VST3:** `~/Library/Audio/Plug-Ins/VST3/Haba the Jut/`
- **AU:** `~/Library/Audio/Plug-Ins/Components/`
- **LV2:** `~/Library/Audio/Plug-Ins/LV2/`
- **Standalone:** `/Applications/BBD Delay 2.app`

### Windows (`x86_64`)

Extract `BBD-Delay-2-vX.Y.Z-windows-x86_64.zip` and right-click `install.bat` → **Run as administrator** (use `uninstall.bat` to remove).

Manual plugin folders:
- **VST3:** `C:\Program Files\Common Files\VST3\Haba the Jut\`
- **LV2:** `C:\Program Files\Common Files\LV2\`
- **Standalone:** `Standalone\BBD Delay 2.exe`

### Verifying Checksums

```bash
# Linux
sha256sum -c BBD-Delay-2-vX.Y.Z-linux-x86_64.sha256

# macOS
shasum -a 256 -c BBD-Delay-2-vX.Y.Z-macos-universal.sha256
```

```powershell
# Windows (PowerShell)
Get-FileHash .\BBD-Delay-2-vX.Y.Z-windows-x86_64.zip -Algorithm SHA256
Get-Content .\BBD-Delay-2-vX.Y.Z-windows-x86_64.sha256
```

## Building from Source

### CMake (Recommended, Cross-Platform)

Requirements:

- CMake 3.22+
- A C++17 compiler (GCC/Clang on Linux, Xcode/Clang on macOS, MSVC on Windows)
- JUCE 9 (fetched automatically via CMake `FetchContent`, or pass a local checkout via `-DJUCE_DIR=/path/to/JUCE`)

Configure and build (Release):

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

The built plugins are written to `build/BBDDelay2_artefacts/Release/`. To automatically copy plugins to your plugin directories after building (including VST3 into `.../VST3/Haba the Jut/`), add `-DPLUGIN_COPY_AFTER_BUILD=ON`.

---

## Credits & Third-Party Libraries

- **[JUCE Framework](https://juce.com/) ([GitHub](https://github.com/juce-framework/JUCE))**  
  Cross-platform C++ audio plugin and GUI framework by Raw Material Software Limited.  
  *License: GNU General Public License v3.0 (GPL-3.0) / JUCE Commercial License.*

- **[Steinberg VST3 Interface](https://www.steinberg.net/)**  
  VST is a registered trademark of Steinberg Media Technologies GmbH.

---

## License

Because this project uses the open-source edition of the **JUCE** framework, it is distributed under the **[GNU General Public License v3.0 (GPL-3.0)](LICENSE)**.

---

## Author

**Hagen Barz** – [hagenbarz.de](https://hagenbarz.de)
