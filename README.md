# 🐎 DERBY DS — 닌텐도 DS / DSi 경마 시뮬레이터

커펌된 **닌텐도 DSi (TWiLight Menu++)** 와 melonDS · DeSmuME · Lemuroid 같은 에뮬레이터에서 실제로 동작하는
홈브루 경마 게임입니다. C 언어 + [libnds](https://github.com/devkitPro/libnds) (`devkitARM`)로 작성했고,
GitHub Actions가 `main` 브랜치에 푸시할 때마다 `.nds` ROM을 자동으로 빌드합니다.

| 타이틀 | 베팅 화면 |
| --- | --- |
| ![타이틀](docs/screenshots/01_title.png) | ![베팅](docs/screenshots/02_betting.png) |
| **레이스 (CHEER 부스트)** | **결과** |
| ![레이스](docs/screenshots/03_race.png) | ![결과](docs/screenshots/04_result.png) |

*(스크린샷은 ROM과 **완전히 같은** `source/game.c` · `source/gfx.c`를 PC에서 컴파일한
`tools/preview.c`로 찍은 실제 화면입니다.)*

---

## 게임 소개

800m 잔디 트랙을 달리는 다섯 마리 말에 베팅하고, 경주 중 **CHEER!** 버튼으로 응원해서
고른 말을 부스트하는 경마 시뮬레이터입니다.

- **둥근 화면 2장을 모두 2D 비트맵으로 직접 그립니다.**
  - **위 화면(경마장)**: 하늘 그라데이션, 흘러가는 구름, 언덕, 관중석과 깃발, 나무, 흰 울타리,
    잔디 줄무늬 트랙 5개 레인, `200M` · `400M` · `600M` 표지판, `FINISH` 체커 결승선, 출발 게이트(적색→녹색 신호등),
    갤로핑하는 말 5필(4프레임 다리 애니메이션 + 몸통 바운스, 기수 실크 색, 안장 번호), 전력질주 먼지 파티클,
    경주 리더를 따라가는 스크롤 카메라, 상단 HUD(`RACE #`, 타이머, `1ST <선두 말>`)
  - **아래 화면(콘솔)**: 베팅 화면(은행 잔고·베팅액·5필 목록: 능력치 `SPD/STA/LCK` 바, 배당 `x1.6~x6.5`, 전적 `W/L`),
    실시간 순위표(1~5위, 진행 바, 선두와의 거리 `+2.4M`), `CHEER!` 게이지, 결과 화면(우승마, 최종 순위·기록, 상금, 전적)
- **소리**: 외부 오디오 파일 없이 NDS PSG 하드웨어(사각파 + 노이즈)로만 생성합니다.
  버튼 클릭, 베팅 변경, 카운트다운 비프, 출발 벨, 응원 부스트 스위프, 결승음, 승리/패배 징글, 충전음.
  `SELECT` 또는 아래 화면 오른쪽 위 스피커 아이콘으로 음소거할 수 있습니다.
- **진행**: 첫 시작 자금 **1,000 G**. `RACES`, `WINS`, `BEST`(역대 최고 잔고)를 계속 기록합니다.
  잔고가 0원이 되면 언제든 `REFILL +500G` 버튼이 나타납니다.

### 다섯 마리 말

| # | 이름 | 성향 | 특징 |
| --- | --- | --- | --- |
| 1 | `MINT COMET` | 밸런스형 | 민트/청록색 실크 |
| 2 | `RED THUNDER` | 선행형 | 최고 속도를 뽑지만 후반에 지침 |
| 3 | `GOLD 420` | 꾸준함형 | 안정적인 올라운더 (깜짝 이스터에그 숫자!) |
| 4 | `SHADOW BYTE` | 추입형 | 출발은 느리지만 후반 추입 |
| 5 | `LUCKY STAR` | 요행형 | 서지·스퍼트가 많은 도박마 |

매 레이스마다 말들의 `SPD / STA / LCK` 능력치가 조금씩 새로 뽑히고, 그에 따라 배당(`x1.6 ~ x6.5`)도
다시 계산됩니다. 배당은 수천 번의 시뮬레이션으로 **실제 승률에 맞도록 보정**했습니다
(로그-승산 회귀 + 몬테카를로 검증 — `tools/preview.c` 참고).

### 경주 물리 (요약)

- 기본 속도 = `20.0 + 0.05 × SPD` m/s, 800m를 약 **35초**에 달립니다(카운트다운 3초 별도).
- **체력**: 속도에 비례해 소모되고, 25% 아래로 떨어지면 점점 느려집니다(최대 −28%). `STA`가 높을수록 늦게 지칩니다.
- **페이스 변화**: 1.2~2.5초마다 무작위로 ±3% 출렁입니다.
- **서지(자연 추진)** · **라스트 200m 스퍼트**: `LCK`가 높을수록 자주 터집니다.
- **응원 부스트**: 게이지가 가득 차면 `CHEER!`로 약 1.7초 동안 **+6% 속도** 부스트(게이지 재충전 ~7.5초).

## 조작

| 상황 | 터치 | 버튼 |
| --- | --- | --- |
| 타이틀 | 화면 아무 곳이나 탭 | `A` / `START` |
| 말 고르기 | 말 줄을 탭 | `↑` / `↓` |
| 베팅액 | `-100` `+100` `HALF` `ALL` 버튼 | `←` `→` (길게 누르면 연속) · `L` = HALF · `R` = ALL |
| 레이스 시작 | 초록색 `START RACE` 버튼 | `A` / `START` |
| 잔고 0원 | 노란색 `REFILL +500G` 버튼 | `A` / `START` |
| 경주 중 응원 | 아래 화면 `CHEER!` 패널을 탭 | `A` / `B` / `L` / `R` (게이지가 가득 찼을 때) |
| 결과 → 다음 경주 | `NEXT RACE` 버튼을 탭 | `A` / `START` / `B` |
| 음소거 | 아래 화면 우상단 스피커 아이콘 | `SELECT` |

## DSi에 넣는 방법 (TWiLight Menu++)

1. GitHub **Releases**(또는 Actions 아티팩트)에서 **`ds-horse-racing.nds`** 를 내려받습니다.
2. SD카드의 **`sd:/roms/nds/`** 폴더에 복사합니다. (폴더가 없으면 만드세요)
3. DSi에서 **TWiLight Menu++** 를 실행하고 ROM 목록에서 **DERBY DS** 를 선택합니다.
   (배너: `DERBY DS` / `Horse Racing Simulator` / `v1.0.1 by cheolgwongwon-crypto`)

### 에뮬레이터

- **melonDS** · **DeSmuME** · **Lemuroid** · **DraStic** 등 표준 NDS 에뮬레이터에서 동작합니다.
  (`.nds` 파일을 열기만 하면 됩니다. 터치 화면은 마우스로 클릭)

## 실제 DSi 하드웨어 안전 설계

- **디스플레이**: 두 화면 모두 `MODE_5_2D` + `BgType_Bmp16` (`BgSize_B16_256x256`, 16비트 색).
  메인 엔진은 VRAM A, 서브 엔진은 VRAM C(`VRAM_C_SUB_BG`)를 사용합니다.
- **VRAM에 직접 쓰지 않습니다**: 모든 그리기는 32바이트 정렬된 정적 RAM 프레임버퍼
  `static u16 top_fb[256*192]`, `bot_fb[256*192]` 에서 소프트웨어로 수행한 뒤,
  `DC_FlushRange()` 로 데이터 캐시를 비우고 **VBlank 직후 `dmaCopyWords()`(32비트 DMA)** 로 VRAM에 복사합니다.
  8비트 VRAM 쓰기 · VRAM 직접 그리기 · 프레임 중간 갱신이 없어 실제 기기에서 깨짐이 없습니다.
- **고정 60fps 루프**: `swiWaitForVBlank()` 동기화, ARM9(67MHz)에서 한 프레임 렌더링이 여유롭게 끝납니다.
- **오디오**: ARM7 사운드 드라이버를 통한 PSG 채널(사각파 4 + 노이즈 1)만 사용, 외부 파일 없음.
- **입력**: `scanKeys()` 키패드 + `touchRead()` 터치(좌표 보정 포함).
- **랜덤 시드**: calico(libnds v2)의 하드웨어 타이머 2·3은 시스템 틱 스케줄러가 쓰므로 건드리지 않고,
  `tickGetCount()` + `REG_VCOUNT` + 프레임 카운터를 섞어 매번 다른 레이스가 나옵니다.
- **전원 관리**: `while (pmMainLoop())` 루프로 calico가 덮개 절전·전원 버튼·소프트 리셋을 처리합니다.
  2D 하드웨어는 `powerOn(POWER_ALL_2D)`를 `videoSetMode()`보다 먼저 켭니다.

## 변경 기록

- **v1.0.1** — melonDS·실기기에서 게임이 바로 튕기던 크래시 수정. calico가 예약해 둔 하드웨어 타이머 3(`TIMER_DATA(3)`/`TIMER_CR(3)`)을 RNG 시드용으로 덮어쓰던 코드를 제거하고 `tickGetCount()` 기반 시드로 교체, 루프를 `while (pmMainLoop())`로 변경, `powerOn(POWER_ALL_2D)`를 비디오 초기화보다 먼저 호출.
- **v1.0.0** — 첫 릴리스.

## 자동 빌드 (GitHub Actions)

워크플로 파일 원본은 [`ci/build.yml`](ci/build.yml) 입니다. GitHub에 올릴 때는 이 파일을
`.github/workflows/build.yml` 위치에 두면 됩니다 (예: `mkdir -p .github/workflows && cp ci/build.yml .github/workflows/build.yml`).
Pickle GitHub 앱처럼 `workflows` 권한이 없는 토큰은 워크플로 파일이 포함된 푸시를 거부하므로,
저장소에는 `ci/build.yml`로 함께 보관하고 GitHub 웹에서 한 번 복사해 넣으면 됩니다.

`ci/build.yml`:

- **트리거**: `main` 브랜치 push, Pull request, 수동 실행(`workflow_dispatch`), `v*` 태그
- `ubuntu-latest` 러너에서 `docker run devkitpro/devkitarm:latest make` 로 빌드 (체크아웃·아티팩트 업로드가 호스트 러너에서 그대로 동작)
- `ds-horse-racing.nds` 와 `.sha256` 를 Actions 아티팩트로 업로드
- **`v*` 태그**를 푸시하면 GitHub Release를 만들고 `.nds` 를 첨부

```bash
# 새 버전 릴리스
git tag v1.0.1
git push origin v1.0.1
```

## 직접 빌드하기

### Docker 한 줄 빌드

```bash
docker run --rm -v "$PWD:/work" -w /work devkitpro/devkitarm:latest make -j$(nproc)
# -> ds-horse-racing.nds
```

### devkitPro pacman 설치 후

```bash
export DEVKITPRO=/opt/devkitpro
export DEVKITARM=$DEVKITPRO/devkitARM
make -j$(nproc)
```

## 프로젝트 구조

```
source/
  main.c      NDS 플랫폼 레이어: VRAM/BG 설정, VBlank DMA, 입력, PSG 사운드 엔진
  game.h/.c   게임 상태 머신 · 레이스 물리 · 베팅/배당 · 두 화면 렌더러 (하드웨어 무관)
  gfx.h/.c    256x192 소프트웨어 렌더러: 사각형·원·둥근 사각형·그라데이션·텍스트
  font.h      5x7 ASCII 비트맵 폰트 (1x/2x/3x… 확대, 그림자)
  sprites.h   말 픽셀아트(몸통+기수 34x16 ASCII 아트, 4프레임 다리 포즈), 구름·스피커·화살표 아이콘
tools/
  preview.c   PC용 스크린샷 생성 + 배당/승률 몬테카를로 검증 도구
docs/screenshots/  README용 스크린샷
Makefile      devkitARM / libnds 표준 Makefile (TARGET := ds-horse-racing)
```

### 호스트 도구로 화면 미리보기 · 밸런스 검증

ROM과 같은 `game.c` · `gfx.c` 를 PC에서 컴파일합니다. (Zig, GCC, Clang 아무거나)

```bash
mkdir -p shots
zig cc -O2 -o preview tools/preview.c source/game.c source/gfx.c     # 또는 gcc ...
./preview shots          # shots/*.ppm 스크린샷 (타이틀 ~ 결과)
./preview stats 2000     # (응원 없이) 2000경주 승률 · 배당 보정 통계
./preview sim 500        # 스마트 플레이어 vs 랜덤 플레이어 승률·잔고 시뮬레이션
```

최근 검증 결과 (1,500~3,000경주 기준):

| 배당 구간 | 실제 승률 | 배당이 말하는 확률(88% 환수) |
| --- | --- | --- |
| x1.6 ~ x1.9 | 61~63% | ~53% (상한선 보정) |
| x2.0 ~ x2.9 | 38~41% | ~37% |
| x3.0 ~ x3.9 | 26~28% | ~26% |
| x4.0 ~ x4.9 | 19~20% | ~20% |
| x5.0 ~ x6.5 | ~6% | (x6.5 상한 — 오래 걸리는 말은 실제로 드물게 이김) |

- 응원을 하지 않으면 배당에 맞는 공정한 승률, **응원을 잘 하면** 승률이 크게 올라갑니다.
- 평균 레이스 길이 약 38초(카운트다운 3초 포함).

## 라이선스 · 크레딧

- 게임 코드: cheolgwongwon-crypto (`@cheolgwongwon-crypto`)
- 빌드: [devkitPro](https://devkitpro.org) devkitARM + libnds (zlib license)
- `GOLD 420` — 깜짝 이스터에그 🥳
