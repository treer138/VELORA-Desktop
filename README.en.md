<h1 align="center"><img src="docs/cover.svg" width="100%" alt="VELORA Desktop · Blood 4.0 · Beta 3"></h1>

Beta 3 accelerates the filters, EQ and spatial processing using NEON on Apple Silicon and AVX2 on supported Windows PCs. The app compares output at startup and falls back to the original engine if necessary.

<p align="center">
  <a href="LICENSE"><img src="docs/license.svg" width="156" height="24" alt="Apache License 2.0"></a>
</p>

<p align="center">
  <strong>More bass on your speakers, clearer voices in your headset.</strong><br>
  Process the Windows default output and recall your settings for each device.
</p>

<p align="center">
  <a href="https://github.com/treer138/VELORA-Desktop/releases/download/v1.0.0-beta.3/VELORA-Desktop-1.0.0-beta.3-macos-arm64.zip"><strong>Download for Mac</strong></a>　·　<a href="https://github.com/treer138/VELORA-Desktop/releases/download/v1.0.0-beta.3/VELORA-Desktop-1.0.0-beta.3-windows-x64.zip"><strong>Download for Windows x64</strong></a>　·　<a href="#windows-x64">Setup</a>　·　<a href="CHANGELOG.md">Changelog</a>　·　<a href="https://github.com/treer138/VELORA-Desktop/releases/tag/v1.0.0-beta.3">Release &amp; SHA-256</a>　·　<a href="README.md">한국어</a>
</p>

> Install [VB-CABLE](https://vb-audio.com/Cable/) separately for Windows. For one browser tab, use [VELORA Web](https://github.com/treer138/VELORA-Web) on its own.

<p align="center">
  <img src="assets/preview.png" width="540" alt="Windows app with USB speakers, original audio toggle and 100% strength">
</p>

Play a familiar track. Switch between **원음** (original) and **벨로라** (processed) to hear what changes in the stereo image, bass and vocals. Blood 4.0 processes stereo audio locally at 48 kHz. The interface is in Korean.

## Mac · Apple Silicon, macOS 15 or later

Extract the ZIP and copy VELORA.app to Applications. This beta is ad hoc signed and has no Apple notarization. Install [BlackHole 2ch](https://github.com/ExistentialAudio/BlackHole) separately, select it as system output and select the physical output in VELORA. Use 48 kHz stereo. Grant audio input access and press **시작**. Restore the system output manually when finished.

## Windows x64

The Windows build is unsigned. Exit any earlier version from the tray and back up VeloraData. Beta 3 installs to a separate folder. See the [installer guide](docs/windows-auto.txt) for migration and CPU testing.

If your device is missing, use **Windows 소리 설정** to open Sound settings. **VB-CABLE 공식 사이트** opens the official driver page. Return to the compact view or select **다시 확인** to refresh, then press **시작** to start.

1. Install [VB-CABLE](https://vb-audio.com/Cable/) separately. Set the virtual endpoints and your speakers or headphones to stereo, 48 kHz. Start at low volume with your physical output selected as the Windows default.
2. Extract the Windows ZIP from GitHub Releases, or build below. Run **Velora-Setup.exe** and accept the installation. Start VELORA Desktop Beta 3 from the Start menu. It tries to switch the default output to CABLE Input and play through your original device. Use **Velora.exe --paused** for manual startup.
3. Under **상세 설정** (details), check the physical output and device type. Balanced starts at 100% and adds bass and clarity to the device tuning. Try 0–200% strength or select Vocal, Bass, Cinema, Gaming or Studio.
4. Closing the window keeps audio running. Use **정지** (stop) or the tray menu **완전 종료** (exit) to restore output. Login startup is opt-in. Disable it before moving or removing the executable.

<p align="center">
  <img src="assets/demo.gif" width="540" alt="Animated VELORA ring"><br>
  <sub>The ring follows the audio level. This example uses simulated levels.</sub>
</p>

If sound stops, select the physical device in Windows Sound settings and restart playback. Default switching depends on an undocumented Windows interface. The recovery process cannot guarantee restoration after every failure. Apps locked to another device can bypass VELORA. Avoid running multiple audio processors on the same route.

## Bring your own EQ

Open **EQ 불러오기** and try [Soft Warmth](presets/Soft-Warmth.txt). Import a compatible Equalizer APO parametric text file, including compatible AutoEq exports. Use **프리셋 저장** to share tuning, strength, effect switches, trim, width and matching. The device selection and login setting stay local. On Windows, settings load automatically when the same output returns.

### Windows device profiles and recovery

Each Windows output ID gets its own preset, custom filters, tone, width, strength, trim, effects, matching and device-type preferences. Original comparison is temporary. Changes are saved after about 450 ms and flushed before switching devices or exiting. Run from a writable directory and keep **VeloraData** beside the executable when updating. Reset clears the current device's tuning and imported EQ. Analog devices sharing an endpoint share settings.

If the active output or cable disappears, VELORA waits for the same pair. Windows may change its default output independently. Cancel via **재연결 취소** in the app or tray. If the pair is present but opening it fails five times, check the format and press **시작**. Stopping manually cancels retries.

Supported input includes optional Preamp (−24 to 0 dB), 1–12 active PK, LSC or HSC filters (20–20,000 Hz, −12 to +9 dB, Q 0.2–12). GraphicEQ, Include and convolution are unsupported. The Custom EQ mode still uses the engine's processing. For comparison use the original button.

Device memory and reconnection are Windows features. Profile persistence was checked across app restarts on two Windows outputs. Reconnection and cancellation were simulated. Physical USB removal and sleep recovery still need hardware testing.

## Build and test

Windows x64 with Blood 0.0.30 and Zig 0.13.0 and Python 3 (pefile 2024.8.26) on PATH, from PowerShell

    ./scripts/build-win.ps1

macOS 15 (Apple Silicon)+ with Xcode command line tools, experimental

    bash scripts/build-mac.sh

Both scripts run the DSP tests and write ZIPs to build/. On Mac, install [BlackHole 2ch](https://github.com/ExistentialAudio/BlackHole) separately. Select it as the system output, choose physical speakers in VELORA, grant audio input permission and press 시작. Restore the system output manually when finished. The Mac build uses a separate native interface and ad hoc signing. The offline DSP tests run without audio hardware.

## Audio path and checks

The native host feeds interleaved stereo into a ring buffer. The shared Blood 4.0 engine applies EQ, stereo and harmonic processing, four optional effects, level matching and peak control. The Windows ring reads band activity from the final stream. The demo above uses simulated levels.

Tests cover EQ round trips, preset changes, nonfinite inputs, mono stability, ring recovery and 144-frame bypass alignment (3 ms at 48 kHz, excluding device buffering). A Windows x64 development run processed 10 seconds of synthetic audio in 0.034 seconds by C clock. The Balanced level difference was +0.0065 dB on the test signal. These figures describe one test, not end-to-end latency or perceived loudness across music.

See [third-party notices](THIRD_PARTY_NOTICES.md) and [contributing](CONTRIBUTING.md).

[License](LICENSE)
