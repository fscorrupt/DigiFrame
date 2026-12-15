/* DigiFrame — GIF decode callbacks + open/close + character pack */
#pragma once
#include "default_gifs.h"   // embedded default pack (auto-generated)

/**********************  5. GIF CALLBACKS  ****************************/
void *GIFOpenFile(const char *fname, int32_t *pSize) {
  fsGifFile = LittleFS.open(fname);
  if (fsGifFile) { *pSize = fsGifFile.size(); return (void *)&fsGifFile; }
  return NULL;
}
void GIFCloseFile(void *pHandle) {
  File *f = static_cast<File *>(pHandle);
  if (f) f->close();
}
int32_t GIFReadFile(GIFFILE *pFile, uint8_t *pBuf, int32_t iLen) {
  File *f = static_cast<File *>(pFile->fHandle);
  int32_t n = iLen;
  // Clamp to the bytes remaining. (The AnimatedGIF SD example subtracts an
  // extra byte here to dodge an SdFat seek() quirk — LittleFS has no such
  // quirk, and withholding the final byte truncates the last frame, which
  // breaks playback of many real-world GIFs.)
  if ((pFile->iSize - pFile->iPos) < iLen) n = pFile->iSize - pFile->iPos;
  if (n <= 0) return 0;
  n = (int32_t)f->read(pBuf, n);
  pFile->iPos = f->position();
  return n;
}
int32_t GIFSeekFile(GIFFILE *pFile, int32_t iPosition) {
  File *f = static_cast<File *>(pFile->fHandle);
  f->seek(iPosition);
  pFile->iPos = (int32_t)f->position();
  return pFile->iPos;
}
/* GIF display geometry — computed once in openGif, used when blitting */
static int   gifOffX = 0, gifOffY = 0;       // top-left draw offset on panel
static float gifScaleX = 1.0f, gifScaleY = 1.0f;  // > 1 means downscale
static bool  gifNeedsScale = false;

/* Persistent panel-space canvas (RGB565, allocated in PSRAM via initPsramGlobals()). */

/* Decode one GIF scan line straight into the panel-space canvas, applying
 * the centering offset and (if needed) downscale as we go. Transparent
 * pixels keep whatever the previous frame left there — that's how
 * incremental GIF frames composite; disposal method 2 clears to background. */
void GIFDraw(GIFDRAW *pDraw) {
  if (!gifCanvas) return;
  uint16_t *pal = pDraw->pPalette;
  int srcY = pDraw->iY + pDraw->y;                // source (GIF canvas) row
  int w    = pDraw->iWidth;
  uint8_t *s = pDraw->pPixels;                    // s[x] maps to source x = iX + x

  bool    hasT  = pDraw->ucHasTransparency;
  uint8_t tr    = pDraw->ucTransparent;
  bool    disp2 = (pDraw->ucDisposalMethod == 2);

  int py = gifNeedsScale ? gifOffY + (int)(srcY / gifScaleY)
                         : gifOffY + srcY;
  if (py < 0 || py >= PANEL_H) return;
  uint16_t *dst = gifCanvas + py * PANEL_W;

  for (int x = 0; x < w; x++) {
    uint8_t c = s[x];
    int srcX = pDraw->iX + x;
    int px = gifNeedsScale ? gifOffX + (int)(srcX / gifScaleX)
                           : gifOffX + srcX;
    if (px < 0 || px >= PANEL_W) continue;
    
    if (hasT && c == tr) {
      if (disp2) dst[px] = 0; // disposal method 2: restore to background (black)
      continue;               // otherwise leave prior pixel in place
    }
    
    dst[px] = pal[c];
  }
}

/* Push the composited canvas onto the panel back buffer. Called once per
 * frame after playFrame() and before flipDMABuffer(). */
void blitGifCanvas() {
  if (!gifCanvas) return;
  for (int y = 0; y < PANEL_H; y++) {
    uint16_t *row = gifCanvas + y * PANEL_W;
    for (int x = 0; x < PANEL_W; x++) dma->drawPixel(x, y, row[x]);
  }
}

bool openGif(const String &path, bool userPlay = false) {
  if (!gifPtr || !gifCanvas) return false;
  if (gifOpen) { gifPtr->close(); gifOpen = false; }
  if (!LittleFS.exists(path)) return false;
  if (gifPtr->open(path.c_str(), GIFOpenFile, GIFCloseFile,
                   GIFReadFile, GIFSeekFile, GIFDraw)) {
    gifOpen = true;
    gifIsUserPlay = userPlay;
    currentGifPath = path;

    // Fresh panel-space canvas for this GIF
    memset(gifCanvas, 0, GIF_CANVAS_BYTES);

    // Compute centering + scale-to-fit geometry
    int cw = gifPtr->getCanvasWidth();
    int ch = gifPtr->getCanvasHeight();
    if (cw <= 0) cw = PANEL_W;
    if (ch <= 0) ch = PANEL_H;

    if (cw <= PANEL_W && ch <= PANEL_H) {
      // Fits as-is — just center it
      gifOffX       = (PANEL_W - cw) / 2;
      gifOffY       = (PANEL_H - ch) / 2;
      gifScaleX     = 1.0f;
      gifScaleY     = 1.0f;
      gifNeedsScale = false;
    } else {
      // Scale down to fit while preserving aspect ratio
      float sx = (float)cw / PANEL_W;
      float sy = (float)ch / PANEL_H;
      float scale = (sx > sy) ? sx : sy;   // uniform scale — use the larger ratio
      gifScaleX     = scale;
      gifScaleY     = scale;
      int dw = (int)(cw / scale);
      int dh = (int)(ch / scale);
      gifOffX       = (PANEL_W - dw) / 2;
      gifOffY       = (PANEL_H - dh) / 2;
      gifNeedsScale = true;
    }

    logLine("GIF " + String(cw) + "x" + String(ch) +
            (gifNeedsScale ? " -> scaled, " : " -> centered, ") +
            "off=" + String(gifOffX) + "," + String(gifOffY));

    // Clear both buffers so stale content doesn't bleed through transparent pixels
    dma->fillScreen(0); dma->flipDMABuffer();
    dma->fillScreen(0); dma->flipDMABuffer();
    return true;
  }
  // open failed — surface the decoder's reason (e.g. GIF_TOO_WIDE for
  // oversized GIFs) instead of silently staying on the clock.
  logLine("GIF open FAILED: " + path + " err=" + String(gifPtr->getLastError()));
  return false;
}
void closeGif() {
  if (gifOpen && gifPtr) { gifPtr->close(); gifOpen = false; }
}

/* One-time seed of the embedded default GIF pack onto LittleFS. The
 * marker file makes this run exactly once per filesystem, so GIFs the
 * user deletes from the dashboard stay deleted across reboots. */
void seedDefaultGifs() {
  if (LittleFS.exists("/.gifs_seeded")) return;
  int n = 0;
  for (size_t i = 0; i < DEFAULT_GIF_COUNT; i++) {
    const DefaultGif &g = DEFAULT_GIFS[i];
    if (LittleFS.exists(g.path)) continue;      // don't clobber an upload
    File f = LittleFS.open(g.path, "w");
    if (!f) { logLine("seed FAILED: " + String(g.path)); continue; }
    f.write(g.data, g.len);
    f.close();
    n++;
  }
  File m = LittleFS.open("/.gifs_seeded", "w");
  if (m) { m.print("1"); m.close(); }
  logLine("default GIF pack: seeded " + String(n) + " gifs");
}

/* Character pack: any GIF named c_*.gif belongs to the random cameo
 * pool (upload via the dashboard with "character pack" checked). */
String pickRandomChar() {
  String names[16];
  int n = 0;
  File root = LittleFS.open("/");
  File f = root.openNextFile();
  while (f && n < 16) {
    String nm = f.name();
    if (nm.startsWith("c_") && nm.endsWith(".gif")) names[n++] = "/" + nm;
    f = root.openNextFile();
  }
  if (n == 0 && LittleFS.exists("/idle.gif")) return "/idle.gif";
  if (n == 0) return "";
  return names[esp_random() % n];
}
