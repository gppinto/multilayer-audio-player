# MP3/WAV Multi-Layer Player

A high-performance multi-track audio player written in C++17 (Qt5 / ALSA).  
Supports simultaneous playback of multiple tracks with per-instance volume control, pause/resume, and loop.  
Originally developed as a performance tool for the [OBE project](https://obesound.weebly.com).

---

## Features

- **Multi-track playback** — load a folder, play multiple tracks concurrently
- **Per-instance control** — each play spawns an independent instance; pause/resume via UNIX signals
- **Oscilloscope widget** — real-time waveform display per track
- **Waveform display** — amplitude overview on load
- **Volume control** — per track and per instance
- **Loop control** — toggle per track
- **Lock-free atomics** — minimal thread contention between playback instances
- **ffplay backend** — hardware-accelerated decode (MP3, WAV, FLAC, OGG, AAC)

---

## Performance vs Python version

| Metric | Python (pygame) | C++ |
|---|---|---|
| Startup | ~2–3 s | ~0.1 s |
| Memory (idle) | ~80 MB | ~5 MB |
| CPU (idle) | ~5–10% | <1% |
| Concurrent streams | limited | 64+ |

---

## Dependencies

```bash
# C++17 compiler, Qt5, ffmpeg
sudo apt-get install qtbase5-dev libqt5widgets5 qtbase5-dev-tools ffmpeg
```

---

## Build

```bash
make
./mp3player
```

For GUI build:

```bash
make -f Makefile_gui
./mp3player_gui
```

---

## Architecture

```
AudioPlayer
├── Playback management (ffplay subprocess per instance)
├── Monitor thread per instance (SIGSTOP/SIGCONT for pause/resume)
├── Volume / loop / position (lock-free atomics)
└── Duration detection via ffprobe

TrackWidget (Qt5)
├── OscilloscopeWidget   real-time waveform
├── Play / Pause / Stop controls
└── Volume slider
```

---

## Usage

```
1. Load folder    — scans directory for MP3/WAV/FLAC/OGG files
2. List tracks    — show loaded tracks
3. Play track     — start playback (can run multiple instances per track)
4. Pause track    — pause / resume
5. Stop instance  — stop most recent instance of a track
6. Set volume     — 0.0 to 1.0
7. Toggle loop    — enable / disable loop
8. Show status    — list active playback instances
9. Stop all       — silence everything
0. Exit
```

---

## License

MIT
