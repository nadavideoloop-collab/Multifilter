# Prism Rack: 4모듈·20이펙트 스테레오 멀티이펙트 플러그인 (VST3 / AU / Standalone)

![Prism Rack](docs/screenshot.png)

모듈 4개에 이펙트 20개가 들어 있는 스테레오 멀티이펙트입니다. 모듈 순서를 바꿀 수 있고, Capture, Gesture, Drift, 탭 템포를 지원합니다.
JUCE 8과 C++17로 작성했고, Windows, macOS, Linux에서 빌드됩니다.

---

## 1. 바로 설치하기

### Windows / macOS (GitHub에서 자동 빌드)
1. 이 폴더 전체를 새 GitHub 저장소에 올립니다. 비공개 저장소도 괜찮습니다.
2. 올리면 **Actions** 탭에서 `Build Prism Rack`이 자동으로 실행됩니다. 약 10~15분 걸립니다.
3. 실행이 끝나면 맨 아래 **Artifacts**에서 `PrismRack-Windows` 또는 `PrismRack-macOS`를 내려받습니다.
4. 설치 위치
   - Windows: `Prism Rack.vst3` 폴더를 `C:\Program Files\Common Files\VST3\`에 복사합니다.
   - macOS: `Prism Rack.vst3`는 `~/Library/Audio/Plug-Ins/VST3/`에, `Prism Rack.component`(AU)는 `~/Library/Audio/Plug-Ins/Components/`에 복사합니다.
     서명되지 않은 빌드라서, 처음 한 번은 터미널에서 다음 명령을 실행해야 합니다.
     `xattr -cr ~/Library/Audio/Plug-Ins/VST3/"Prism Rack.vst3" ~/Library/Audio/Plug-Ins/Components/"Prism Rack.component"`
5. DAW에서 플러그인을 다시 스캔합니다.

### 직접 빌드하기
필요한 것: CMake 3.22 이상, 그리고 Visual Studio 2022(Windows), Xcode(macOS) 또는 g++(Linux). JUCE는 빌드할 때 자동으로 내려받습니다.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
결과물은 `build/PrismRack_artefacts/Release/` 아래에 생깁니다. `VST3/`, `AU/`(Mac 전용), `Standalone/` 폴더로 나뉩니다.

Linux에서는 다음 패키지가 먼저 필요합니다.
`sudo apt install libasound2-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxcomposite-dev libfreetype-dev libfontconfig1-dev`

---

## 2. 화면 구성

**위쪽 바**
- **Preset / Category**: 카테고리를 고르면 그 카테고리의 프리셋만 목록에 나옵니다. `<` `>`로 이전·다음 프리셋으로 넘어갑니다.
- **Save / Load**: 사용자 프리셋을 `.prsm` 파일로 저장하고 불러옵니다. 저장 위치는 `문서/Prism Rack/Presets`이고, 저장한 프리셋은 Category의 User 항목에 나옵니다.
- **A / B**: 설정 두 벌을 오가며 비교합니다.
- **Undo / Redo**: 노브 조작을 되돌리고 다시 실행합니다.
- **Oversampling 2x / 4x**: 드라이브와 퍼즈의 거친 디지털 잡음(앨리어싱)이 줄어듭니다. 대신 CPU를 더 씁니다. 켜진 버튼을 다시 누르면 1x로 돌아갑니다.
- **Output Limiter**: 출력이 0dB 가까이 올라가면 부드럽게 눌러 줍니다.
- **Bypass**: 이펙트를 끕니다.

**왼쪽**
- **Input Level, Low Cut, High Cut**: 입력 레벨을 맞추고, 입력의 저역과 고역을 잘라냅니다. Input Meter로 입력 레벨을 확인합니다.
- **MODULES**: 블록을 드래그해서 다른 블록 위에 놓으면 순서가 바뀝니다. REORDER 메뉴에서 24가지 순서 중 하나를 고를 수도 있습니다. 블록 옆 슬라이더는 모듈별 Dry/Wet입니다.

**가운데 4열**: 큰 노브 옆의 작은 노브가 아래 작은 글씨로 적힌 보조 기능입니다.

| 열 | 위쪽 큰 노브 / 작은 노브 | 아래쪽 큰 노브 / 작은 노브 |
|---|---|---|
| CHARACTER | Tilt / Sensitivity | Amount / Effect Vol |
| MOVEMENT | Rate / Drift | Amount / Effect Vol |
| DIFFUSION | Time / Drift | Amount / Effect Vol |
| TEXTURE | **Mix**(전체 드라이/웻) / Variation | Amount / Effect Vol |

- 이펙트 이름을 클릭하면 그 이펙트로 바뀝니다.
- 아래 화면은 모듈마다 다른 것을 보여 줍니다. Character는 파형, Movement는 LFO, Diffusion은 반복음이 줄어드는 모습, Texture는 테이프 릴입니다.
- LED와 풋스위치로 모듈을 켜고 끕니다. 빨간 ▼ ▲는 이전·다음 프리셋입니다.
- 노브는 더블클릭하면 기본값으로 돌아가고, 마우스를 올리면 값이 표시됩니다.

**오른쪽**
- **GESTURE / MOTION CAPTURE**
  1. 대상 노브를 고르고 REC를 누릅니다.
  2. 그 노브를 움직이면 동작이 기록됩니다.
  3. 버튼(STOP)을 다시 누르면 기록한 움직임이 반복 재생됩니다. 화면에 흰 곡선과 재생 위치가 표시됩니다.
  4. 한 번 더 누르면 정지합니다. 최대 20초까지 기록됩니다.
- **TAP TEMPO**: 두드려서 템포를 정합니다.
- **RATE / BPM**: 누를 때마다 Free(Hz/ms), Tap(BPM 음표 단위), Host(DAW 템포) 순서로 바뀝니다.
- **TAP / HOLD: CAPTURE**
  - 짧게 누르면 탭 템포입니다.
  - 길게 누르면 Capture가 시작됩니다. 녹음하고, 다시 길게 누르면 루프 재생, 한 번 더 길게 누르면 정지합니다. 최대 30초까지 녹음할 수 있습니다.
  - LED 색: 빨강 깜빡임은 녹음 중, 초록은 루프 재생 중, 파랑은 템포 박자입니다.
- **CAPTURE: PRE FX / POST FX**: 루프를 이펙트 앞에서 녹음할지 뒤에서 녹음할지 정합니다.
- **TRAILS**: 바이패스할 때 딜레이와 리버브 꼬리가 자연스럽게 사라지게 합니다.
- **BYPASS / PRESETS**: 초록 LED가 켜져 있으면 이펙트가 동작 중입니다. 모듈별로 바이패스에 포함할지는 저장된 설정을 따르며, 기본값은 모두 포함입니다.
- **Master, Loop Level, Stereo Width, Tempo, Output 미터**
- 창 오른쪽 아래 모서리를 끌면 크기를 75%에서 200%까지 바꿀 수 있습니다.

---

## 3. 이펙트 20종

**CHARACTER**
- Drive: 튜브 느낌의 오버드라이브입니다.
- Sweeten: 컴프레서, 프레즌스 EQ, 약한 새츄레이션을 합친 프리앰프입니다.
- Fuzz: 비대칭 클리핑을 쓰는 빈티지 퍼즈입니다.
- Howl: 엔벨로프를 따라가는 공진 필터 퍼즈입니다. Amount를 높이면 거의 발진합니다.
- Swell: 새 음이 들어올 때마다 볼륨이 서서히 올라옵니다. Amount는 상승 시간, Sensitivity는 감지 문턱입니다.

**MOVEMENT**
- Doubler: 더블 트래킹부터 짧은 슬랩백까지 냅니다. Amount는 딜레이 길이입니다.
- Vibrato: 피치를 흔듭니다. Drift를 올리면 사인파가 테이프 같은 무작위 흔들림으로 바뀝니다.
- Phaser: 6단 페이저입니다. Amount는 깊이와 피드백입니다.
- Tremolo: Amount를 올릴수록 사인파에서 각진 사각파 끊김으로 바뀝니다. Drift는 스테레오 폭입니다.
- Pitch: Amount로 -12 ~ +12반음을 정하고 가운데가 원음입니다. Rate는 글라이드 속도, Drift는 미세 디튠과 로파이 거칠기입니다.

**DIFFUSION**: Amount 하나로 믹스와 피드백이 함께 올라갑니다.
- Cascade: BBD 아날로그 딜레이입니다. 어두운 톤이고, Amount를 끝까지 올리면 발진합니다.
- Reels: 테이프 에코입니다. 와우, 플러터, 히스가 들어가고 반복될수록 소리가 열화됩니다.
- Space: 리버브입니다. Time은 공간 크기이고, Amount를 끝까지 올리면 프리즈됩니다.
- Collage: 랜덤 그레인, 역재생, 옥타브 점프, 피치 벤드가 섞인 글리치 딜레이입니다.
- Reverse: 리버스 딜레이입니다. Drift를 0보다 올리면 재생 속도가 -1 ~ +1옥타브 범위에서 바뀝니다.

**TEXTURE**
- Filter: Variation으로 모드를 고릅니다. 낮은 쪽 1/3은 로우패스, 가운데는 틸트, 높은 쪽은 하이패스입니다. Amount는 컷오프이고, 각 구간 안에서 Variation을 올리면 레조넌스가 커집니다.
- Squash: 강한 컴프레서입니다. Variation으로 드라이브를 더합니다.
- Cassette: 와우, 플러터, 고역 손실, 히스, 드롭아웃이 들어갑니다.
- Broken: 모터가 고장 난 기계처럼 속도가 처지고, 소리가 끊기고, 앞으로 튑니다.
- Interference: 비트크러시, 샘플레이트 감소, 크래클, 무선 잡음, 글리치 정지가 들어갑니다. Variation을 낮추면 디지털 쪽, 높이면 라디오 쪽 소리가 됩니다.

---

## 4. 프리셋
DAW의 프리셋(프로그램) 메뉴나 플러그인 오른쪽 위 PRESET 메뉴에서 고릅니다.
카테고리별로 13개가 들어 있습니다.
- Drive: Sweet Doubler, Fuzz Swell, Howling Cascade
- Modulation / Lo-Fi: Lo-Fi Cassette Drift, Warm Drift, Tape Memory, Square Chop
- Ambient: Backwards Cloud, Reverb Into Fuzz, Big Space
- Glitch: Broken Radio, Collage Machine
직접 만든 사운드는 DAW의 사용자 프리셋 저장 기능으로 저장하면 됩니다. 모든 설정이 저장됩니다.
모든 노브와 스위치는 DAW 오토메이션과 MIDI 러닝으로 조작할 수 있습니다.

---

## 5. 파일 구조
```
CMakeLists.txt               빌드 설정 (JUCE 8.0.4 자동 다운로드)
Source/DspUtils.h            딜레이라인, SVF 필터, LFO, 엔벨로프 등 기본 DSP
Source/Effects.h             20개 이펙트와 모듈 클래스
Source/PluginProcessor.*     파라미터, 모듈 체인, Capture/Gesture, 템포, 프리셋
Source/PluginEditor.*        GUI
Tests/TestMain.cpp           오프라인 테스트 (-DPRISM_BUILD_TESTS=ON)
.github/workflows/build.yml  Windows/macOS 자동 빌드
```

라이선스 참고: JUCE는 개인 사용과 연 매출 5만 달러 이하라면 무료로 쓸 수 있습니다(JUCE 8 Starter 라이선스). 판매나 배포를 하려면 JUCE 라이선스 조건을 확인하세요.
