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

---

## 개발 환경

다음 버전으로 개발 및 테스트되었습니다:

| Component | Version |
|----------|---------|
| **Qt** | **5.15.3** |
| **GStreamer** | **1.20.3** |
| **OpenCV** | **4.5.4** |

---

## 스트림 실행 예시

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

---

## 기능 설명

### Snapshot
- 현재 디코딩된 RGB 프레임을 PNG/JPG로 저장

### Recording
- mp4/H.264로 재인코딩(OpenCV VideoWriter 사용)

---

## Latency 측정 방식

### 1) Decode Latency
- decodebin 내부 디코더 요소의 **sink/src pad-probe**로 측정

### 2) Display Latency
- **디코더 출력 → appsink 전달**까지의 시간

---

