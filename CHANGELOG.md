## 1.0.0-beta.3 · Mac과 Windows 음향 가속

- Apple Silicon용 NEON과 Windows x64용 AVX2로 기본 필터, 최대 12밴드 EQ, 공간 음향과 음량 측정을 가속합니다.
- 원음 재생과 설정 전환은 기존 Blood 경로를 사용합니다. 시작할 때 출력과 내부 상태를 비교하고 필요하면 기본 경로로 돌아갑니다.
- Windows 자동 선택 설치 프로그램과 별도 CPU 비교 도구를 제공합니다. 기존 휴대용 앱과 별도 폴더에 설치합니다.
- macOS 15 이상 Apple Silicon용 앱을 제공합니다. 입력용 BlackHole 2ch가 별도로 필요합니다.

## 1.0.0-beta.2 · Blood 4.0

- Shared Blood DSP with Web Beta 3. The Windows ZIP includes core.dll. Keep it beside Velora.exe.
- Retains 48 kHz stereo, 144-frame lookahead, six presets and custom EQ. Settings changes use a 20 ms crossfade.
- macOS 15+ Apple Silicon remains experimental.

# VELORA Desktop 1.0.0 Beta 1

Windows에서 스피커와 헤드셋을 바꿔 쓸 때 마지막 보정 설정을 자동으로 불러옵니다. 처음에는 **Balanced 100%**로 시작해 **원음**과 **벨로라**를 비교해 보세요.

## Windows에서 달라진 점

- **처음 연결** — 스피커와 VB-CABLE 중 어떤 장치가 필요한지 안내하고 간편 화면으로 돌아오면 다시 감지합니다.
- **장치별 자동 저장** — 프리셋, 강도, 사용자 EQ와 효과 설정을 출력 장치별로 기억합니다. 업데이트 시 실행 파일 옆 `VeloraData` 폴더를 유지하세요.
- **자동 재연결** — 장치가 끊기거나 절전에서 복귀하면 같은 장치와 케이블로 다시 연결을 시도합니다. 앱 또는 트레이에서 취소할 수 있습니다.
- **Blood 3.0** — Hi-Fi 튜닝을 Balanced에 통합했습니다. 여섯 가지 기본 프리셋, 사용자 EQ, 0~200% 강도 조절과 자동 음량 보상을 지원합니다.

## 설치

[VB-CABLE](https://vb-audio.com/Cable/)을 별도 설치한 뒤 실제 스피커나 헤드폰을 Windows 기본 출력으로 선택하세요. **VELORA-Desktop-1.0.0-beta.1-windows-x64.zip**을 풀어 `Velora.exe`를 실행하세요. 창을 닫으면 트레이에 남습니다. 완전히 끄려면 트레이에서 **완전 종료**를 선택하세요.

## 검증 범위

Windows x64에서 장치별 설정 저장과 앱 재시작 후 복원을 확인했습니다. 재연결과 취소는 모의 장치로 검사했습니다. 실제 USB 분리, 절전 복귀 및 macOS 실기 동작은 검증 전입니다. macOS는 소스만 제공합니다.
