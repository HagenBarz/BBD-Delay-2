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

## Building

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

The built plugins are written to `build/BBDDelay2_artefacts/Release/`. To automatically copy plugins to your user plugin directory after building, add `-DPLUGIN_COPY_AFTER_BUILD=ON`.

---

## Credits & Third-Party Libraries

- **[JUCE Framework](https://juce.com/) ([GitHub](https://github.com/juce-framework/JUCE))**  
  Cross-platform C++ audio plugin and GUI framework by Raw Material Software Limited.  
  *License: GNU General Public License v3.0 (GPL-3.0) / JUCE Commercial License.*

- **[Steinberg VST3 Interface](https://www.steinberg.net/)**  
  VST is a registered trademark of Steinberg Media Technologies GmbH.

---

## License

Because this project uses the open-source edition of the **JUCE** framework,
it is distributed under the **[GNU General Public License v3.0 (GPL-3.0)](https://www.gnu.org/licenses/gpl-3.0.html)**.

---

## Author

**Hagen Barz** – [hagenbarz.de](https://hagenbarz.de)
