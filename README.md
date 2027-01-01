<h1 align="center"><img src="docs/cover.svg" width="100%" alt="VELORA Desktop · Beta 3"></h1>

<p align="center"><strong>사용하는 컴퓨터에 맞춰 벨로라를 다운로드하세요.</strong></p>

<p align="center">
  <a href="https://github.com/treer138/VELORA-Desktop/releases/download/v1.0.0-beta.3/VELORA-Desktop-1.0.0-beta.3-macos-arm64.zip"><img src="docs/mac.svg" width="310" alt="Mac 다운로드"></a>
  <a href="https://github.com/treer138/VELORA-Desktop/releases/download/v1.0.0-beta.3/VELORA-Desktop-1.0.0-beta.3-windows-x64.zip"><img src="docs/windows.svg" width="310" alt="Windows 다운로드"></a>
</p>

<p align="center">소리 보정 방식은 벨로라가 컴퓨터에 맞춰 자동으로 선택합니다.</p>

| [Mac 설치 안내](#mac에서-시작하기) | [Windows 설치 안내](#windows에서-시작하기) |
|:---:|:---:|
| [BlackHole 2ch](https://github.com/ExistentialAudio/BlackHole)를 별도로 설치하세요. 압축을 풀고 VELORA.app을 응용 프로그램 폴더에 옮기세요. | [VB-CABLE](https://vb-audio.com/Cable/)을 별도로 설치하세요. 압축을 모두 풀고 Velora-Setup.exe를 실행하세요. |

[English](README.en.md) · [릴리스 안내](https://github.com/treer138/VELORA-Desktop/releases/tag/v1.0.0-beta.3) · [변경 내역](CHANGELOG.md)

<p align="center">
  <img src="assets/preview.png" width="540" alt="USB 스피커의 원음 전환과 100% 보정 강도 조절 화면">
</p>

## Mac에서 시작하기

macOS 15 이상을 사용하는 M 시리즈 Mac에서 실행할 수 있습니다. ZIP을 풀고 VELORA.app을 응용 프로그램 폴더에 복사하세요. 이 베타는 임시 서명으로 빌드했으며 Apple 공증을 받지 않았습니다.

1. [BlackHole 2ch](https://github.com/ExistentialAudio/BlackHole)를 별도로 설치합니다. 가상 장치와 실제 출력 장치를 스테레오 48 kHz로 맞추세요.
2. 시스템 출력을 BlackHole 2ch로 바꾸고 벨로라의 **듣는 장치**에서 스피커나 헤드폰을 고릅니다. 오디오 입력 권한을 허용한 뒤 **시작**을 누릅니다.
3. 사용을 마치면 **정지**를 누르고 시스템 출력을 원래 장치로 돌려주세요.

## Windows에서 시작하기

인텔·AMD PC의 64비트 Windows에서 실행할 수 있습니다. 이 베타에는 코드 서명이 없습니다. 이전 버전은 트레이에서 완전히 종료하고 VeloraData를 백업하세요. Beta 3는 별도 폴더에 설치합니다. [설치와 설정 이전 안내](docs/windows-auto.txt)

1. **평소 쓰는 스피커나 헤드폰을 Windows 기본 출력으로 선택합니다.** VB-CABLE을 설치하고 가상 장치와 실제 출력 장치를 스테레오 48 kHz로 맞춥니다. 음량을 낮춰 시작하세요.
2. **다운로드한 ZIP의 압축을 모두 풉니다.** `Velora-Setup.exe`로 설치한 뒤 시작 메뉴에서 **VELORA Desktop Beta 3**를 실행하면 벨로라가 기본 출력을 `CABLE Input`으로 바꾸고 원래 선택한 장치로 소리를 보냅니다. 자동 연결이 안 되면 **상세 설정 → 듣는 장치**를 확인한 뒤 **시작**을 누르세요.
3. **익숙한 곡에서 원음과 벨로라를 번갈아 누릅니다.** 처음에는 Balanced 100%로 듣고, 보컬 뒤의 악기 위치와 저음의 울림을 비교해 보세요. 강도는 0~200%까지 조절할 수 있습니다. 0%에서는 원음으로 전환됩니다.

<p align="center">
  <img src="assets/demo.gif" width="540" alt="벨로라 링 애니메이션"><br>
  <sub>재생 음량에 따라 움직이는 링을 예시 신호로 보여 줍니다.</sub>
</p>

**창을 닫아도 트레이에서 보정이 계속됩니다.** 원래 출력으로 돌아가려면 **정지** 또는 트레이의 **완전 종료**를 누르세요. **Windows 로그인 시 자동 시작**은 상세 설정에서 선택합니다. 자동 연결 없이 열려면 PowerShell에서 `.\Velora.exe --paused`를 실행하세요.

<details>
<summary>첫 화면에 연결 안내가 떠요</summary>

| 실제 출력이 없을 때 | 가상 케이블이 없을 때 |
| --- | --- |
| ![Windows 출력 연결 안내](assets/sound.png) | ![VB-CABLE 연결 안내](assets/setup.png) |
| **Windows 소리 설정**에서 실제 장치를 선택하세요. | **VB-CABLE 공식 사이트**에서 Windows 드라이버를 설치하세요. |

간편 화면으로 돌아오면 장치를 다시 확인합니다. 그래도 연결되지 않으면 **다시 확인**을 누르세요.

</details>

## 장치마다 다르게 듣기

| 프리셋 | 먼저 들어볼 부분 |
| --- | --- |
| Balanced | 저음의 깊이와 고음의 선명도. 이전 Hi-Fi 설정도 이 프리셋으로 열립니다. |
| Vocal | 대사와 노랫말 |
| Bass | 킥과 베이스의 무게감 |
| Cinema | 영화의 공간감과 충격음 |
| Gaming | 효과음의 방향과 거리 |
| Studio | 기본 음색 보정과 네 가지 추가 효과를 끈 상태 |

**상세 설정**에서 공간감, 악기 분리감, 저음 질감, 보컬 입체감을 따로 켜고 끌 수 있습니다. 자동 음량 보상은 보정 전후의 음량 차이를 줄입니다. 장치 유형이 잘못 감지되면 스피커, 노트북, 이어폰, 헤드폰 중 직접 고르세요.

- **자동 저장**. 마지막 조작 약 0.45초 뒤에 프리셋, 강도, 음색, 출력, 좌우 폭, 효과, 음량 보상, 장치 유형 설정과 불러온 EQ를 실행 파일 옆 `VeloraData` 폴더에 저장합니다. 장치 전환과 종료 때도 저장합니다. 원음 비교 상태는 임시입니다.
- **장치 구분**. Windows 출력 ID를 기준으로 기억합니다. 같은 아날로그 단자에 꽂은 두 제품은 설정을 공유할 수 있고 포트나 드라이버가 바뀌면 새 장치로 인식할 수 있습니다.
- **업데이트**. 트레이에서 완전히 종료한 뒤 `VeloraData`를 유지하고 새 버전을 풉니다. 실행 파일을 옮기거나 지우기 전에는 로그인 자동 시작을 해제하세요.
- **초기화**. **보정 초기화**는 현재 장치의 저장된 보정과 Custom EQ를 초기화합니다. 따로 내보낸 파일은 유지됩니다.

### 내 EQ 불러오기와 공유

**EQ 불러오기**에서 [Soft Warmth 예제](presets/Soft-Warmth.txt)를 열어 보세요. 호환되는 Equalizer APO 파라메트릭 텍스트와 AutoEq 내보내기 파일을 읽습니다. **프리셋 저장**은 다른 장치나 사람에게 전달할 설정 파일을 만듭니다. Custom EQ 선택 시 필터 값도 포함됩니다. 장치 선택과 로그인 설정은 공유되지 않습니다.

활성 필터는 PK, LSC, HSC 합계 1~12개까지 지원합니다. 허용 범위는 20~20,000 Hz, −12~+9 dB, Q 0.2~12, 프리앰프 −24~0 dB입니다. GraphicEQ, Include, 컨볼루션은 지원하지 않습니다.

## 소리가 안 날 때

| 증상 | 확인할 점 |
| --- | --- |
| 헤드셋이 끊어짐 | 같은 출력과 케이블이 돌아오면 다시 연결합니다. 대기를 끝내려면 앱이나 트레이에서 **재연결 취소**를 누르세요. |
| 장치가 돌아왔는데 시작되지 않음 | 장치가 감지된 후 연결에 5회 실패하면 재시도가 멈춥니다. 두 장치의 형식과 **듣는 장치**를 확인하고 **시작**을 누르세요. |
| 특정 앱만 보정되지 않음 | 그 앱이 실제 스피커로 직접 출력하는지 확인하세요. Windows 기본 출력으로 바꾸고 재생 앱을 다시 여세요. |
| 종료 후 무음 | Windows 소리 설정에서 실제 스피커나 헤드폰을 다시 선택하세요. 기본 장치 전환은 Windows 비공개 인터페이스를 사용하며 비정상 종료 후 복원이 실패할 수 있습니다. |

브라우저 탭에서만 보정하려면 [VELORA Web](https://github.com/treer138/VELORA-Web)을 이용하세요. 같은 소리에 두 앱의 보정을 동시에 적용하지 마세요.

<details>
<summary>가속 방식과 성능 측정, 직접 빌드하기</summary>

Mac에서는 NEON, 지원되는 Windows PC에서는 AVX2를 사용합니다. 앱을 시작할 때 기본판과 가속판의 출력 및 내부 상태를 비교하고, 일치하지 않으면 기본 방식으로 재생합니다. [CPU 측정 결과와 내 PC에서 비교하는 방법](docs/Windows-CPU.md)

## 빌드와 지원 범위

Windows x64에서는 Blood 0.0.30과 Zig 0.13.0, Python 3을 PATH에 추가하고 python -m pip install pefile==2024.8.26 실행 후 PowerShell에서 `./scripts/build-win.ps1`을 실행합니다. 테스트와 빌드가 끝나면 `build`에 ZIP이 생성됩니다.

macOS 15 이상 Apple Silicon에서는 Blood 0.0.30과 Python 3을 설치하세요. Xcode 명령줄 도구로 `bash scripts/build-mac.sh`를 실행합니다. [BlackHole 2ch](https://github.com/ExistentialAudio/BlackHole)를 시스템 출력으로 지정하고 앱에서 실제 출력을 선택한 뒤 오디오 입력 권한을 허용하세요. 종료 후 출력은 직접 복원합니다. 무음 출력 비교는 실제 오디오 장치 연결과 별개입니다.

[오디오 처리와 검증 범위](README.en.md#audio-path-and-checks) · [문제 제보](https://github.com/treer138/VELORA-Desktop/issues) · [기여 안내](CONTRIBUTING.md) · [외부 구성요소](THIRD_PARTY_NOTICES.md) · [Apache 2.0](LICENSE)

</details>
