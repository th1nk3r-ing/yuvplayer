# yuvplayer

Lightweight YUV/RGB raw data viewer with OpenGL rendering.  
Supports 37 color formats, multiple bit depths, color matrix selection, and real-time pixel inspection.

---

## Supported Formats

### YUV Planar
* YUV444 8-bit, YUV422 8-bit, YUV420 8-bit, YV12 8-bit
* YUV420 10-bit LE/BE, YUV444 10-bit LE/BE
* YUV420 12-bit LE/BE
* YUV420 16-bit LE/BE

### YUV Packed / Semi-planar
* YUV444 (Packed)
* UYVY, YUYV, YVYU, VYUY
* NV12, NV21 (420SP)
* NV16, NV61 (422SP)
* NV24, NV42 (444SP)
* P010 (420SP, 10-bit, little-endian/MSB-aligned)

### RGB / BGR (8-bit)
* RGB24 (RGB888), RGB32 (RGBA8888), RGB16 (RGB565)
* RGB555 (XRGB1555), RGBA5551
* BGR24 (BGR888), BGR32 (BGRA8888), BGR16 (BGR565), BGR555

### RGB High Bit-depth
* RGB48 (16-bit/channel, LE)
* RGBA64 (16-bit/channel, LE)

### Grayscale
* Y (8-bit), Gray16 (16-bit, LE)

---

## Features

* **Color Range**: Limited (16-235) / Full (0-255)
* **Color Matrix**: BT.601 (SD), BT.709 (HD), BT.2020 (UHD)
* **Zoom**: Fit to Window / 4:1 ~ 1:8, mouse wheel zoom around cursor
* **Pan**: drag image with left mouse button when zoomed image exceeds the view
* **Window fits screen**: window is capped to the monitor work area so the bottom controls stay visible
* **Vertical Flip**: toggle the displayed row order / bottom-up formats (view only; saved frames keep source orientation)
* **Real-time Pixel Info**: mouse hover shows source (x,y) and [R,G,B] in title bar
* **Frame Navigation**: menu (Frame menu), slider, keyboard (`→`/`←`, `d`/`f`), goto dialog
* **Playback**: play/pause at 30 fps
* **Segment Overlay**: 64x64 / 32x32 / 16x16 grid markers
* **Save**: frame as YUV444/422/420 or BMP
* **Auto Size Detection**: from filename patterns (CIF, VGA, 1080p, 4K, etc.)
* **Auto Format Detection**: from filename or extension (e.g. `frame_1920x1080_nv12.yuv`, `frame.rgba`)
* **Drag & Drop**: open file by dropping onto the window

Format names are case-insensitive and must be delimited by non-alphanumeric characters. Multi-character names win over the
single-character `y` fallback; when several tokens match, the leftmost one wins. A name adjacent to an explicit bit-depth
marker (e.g. `yuv420_10bit`, `10bit_yuv420`) is not auto-detected as the base format; detection continues with a
non-adjacent format token, or keeps the current format.
Unqualified `rgb`, `rgba`, `bgr`, and `bgra` mean RGB24, RGB32, BGR24, and BGR32 respectively.

---

## Hot Keys

| Key | Action |
|-----|--------|
| `→` / `f` | Next frame |
| `←` / `d` | Previous frame |
| `↑` | Zoom in |
| `↓` | Zoom out |
| `0` | Fit to Window |
| `1` | Actual size (1:1) |
| Mouse wheel | Zoom in / out around cursor |
| Left drag | Pan image when larger than view |
| Double click | Toggle Fit / 1:1 |
| `p` / `Space` | Play / Pause toggle |
| `o` | Open file |
| `g` | Go to frame |
| `x` | Exit |

---

## Build

Requires Visual Studio 2022 with **Desktop development with C++** workload and **MFC for x86** component.

```powershell
# Open "Developer Command Prompt for VS 2022"
msbuild yuvplayer.sln /p:Configuration=Release /p:Platform=Win32
```

Output: `Release\yuvplayer.exe`
