# Stream Display (Linux Version)

**Stream Display** 는 GStreamer 기반의 RTSP/RTP 실시간 영상 뷰어입니다.
디코딩 지연(Decode Latency)과 디스플레이 지연(Display Latency)을 실시간으로 측정하며,
Snapshot 저장 및 Recording 기능을 제공합니다.

---

## 주요 기능

- ✔ RTSP / RTP 스트림 자동 감지
- ✔ H.264 / H.265 / JPEG 지원 (decodebin 기반 자동 디코더 선택)
- ✔ Decode Latency / Display Latency 실시간 표시
- ✔ Snapshot(PNG/JPG), Recording(MP4)
- ✔ FPS / 해상도 / Codec / Status 정보 표시
- ✔ QLabel 기반 비율 유지 렌더링
- ✔ 녹화 품질 설정 (코덱 / 비트레이트 / FPS)
- ✔ RTSP 버퍼 지연 설정 (LAN/WAN 환경 대응)
- ✔ 설정 자동 저장 (QSettings)

---

## 개발 환경

| Component | Version |
|----------|---------|
| **Qt** | **5.15.3** |
| **GStreamer** | **1.20.3** |
| **OpenCV** | **4.5.4** |

---

## 설정

Settings 메뉴에서 다음 항목을 설정할 수 있습니다.

| 항목 | 설명 | 기본값 |
|------|------|--------|
| 스트림 주소 | RTSP / RTP URI | - |
| RTSP 버퍼 지연 | RTP 지터버퍼 지연 (LAN: 0~100ms / WAN: 200~500ms) | 200ms |
| 녹화 코덱 | H.264 / MPEG-4 / XVID | H.264 |
| 녹화 비트레이트 | 500 ~ 50000 kbps | 4000 kbps |
| 녹화 FPS | 1 ~ 120 | 30 |

---

## 스트림 수신 URI 예시

### RTSP
```
rtsp://192.168.0.10:8554/stream
```

### RTP (H.264)
```
rtp://127.0.0.1:5000?h264
```

### RTP (H.265)
```
rtp://192.168.0.10:5004?h265
```

### RTP (JPEG)
```
rtp://127.0.0.1:5000?jpeg
```

---

## GStreamer 테스트 송신 명령어

뷰어 테스트용 로컬 송신 파이프라인입니다.

### RTP H.264
```bash
gst-launch-1.0 videotestsrc is-live=true pattern=ball ! \
  video/x-raw,width=1280,height=720,framerate=30/1 ! \
  x264enc tune=zerolatency bitrate=2000 ! \
  rtph264pay ! \
  udpsink host=127.0.0.1 port=5000
```
뷰어 URI: `rtp://127.0.0.1:5000?h264`

---

### RTP H.265
```bash
gst-launch-1.0 videotestsrc is-live=true pattern=ball ! \
  video/x-raw,width=1280,height=720,framerate=30/1 ! \
  x265enc tune=zerolatency ! \
  rtph265pay ! \
  udpsink host=127.0.0.1 port=5000
```
뷰어 URI: `rtp://127.0.0.1:5000?h265`

---

### RTP JPEG (인코더 없이 가장 빠름)
```bash
gst-launch-1.0 videotestsrc is-live=true pattern=ball ! \
  video/x-raw,width=1280,height=720,framerate=30/1 ! \
  jpegenc ! \
  rtpjpegpay ! \
  udpsink host=127.0.0.1 port=5000
```
뷰어 URI: `rtp://127.0.0.1:5000?jpeg`

---

### RTSP (mediamtx 사용)
```bash
# 1. mediamtx 실행
./mediamtx

# 2. 스트림 송신
gst-launch-1.0 videotestsrc is-live=true pattern=ball ! \
  video/x-raw,width=1280,height=720,framerate=30/1 ! \
  x264enc tune=zerolatency ! \
  rtspclientsink location=rtsp://127.0.0.1:8554/test
```
뷰어 URI: `rtsp://127.0.0.1:8554/test`

---

## 기능 설명

### Snapshot
- 현재 디코딩된 RGB 프레임을 PNG/JPG로 저장

### Recording
- 설정된 코덱/비트레이트/FPS로 MP4 저장 (OpenCV VideoWriter)
- 녹화 중 Settings에서 변경한 값은 다음 녹화부터 적용

---

## Latency 측정 방식

### 1) Decode Latency
- decodebin 내부 디코더 요소의 **sink/src pad-probe**로 측정

### 2) Display Latency
- **paintEvent 진입 → 렌더링 완료**까지의 시간
