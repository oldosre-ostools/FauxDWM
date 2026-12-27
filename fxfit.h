// fxfit.h - decisions that keep the real windows' own borders out of the picture (GPU path).
// Portable: no Windows or D3D here, so h/fittest.cpp can check it anywhere.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// ---- which part of a capture is the window's content
//
// A capture shows the whole native window, border included, and the frame's hole shows only the content. While a window
// is being resized, its new size is known before (or after) the capture of that size arrives. Scaling the crop by the
// ratio of the two sizes then cuts in the wrong place and lets a strip of the native border into the hole. So the scale
// is remembered from the last time the two agreed, and the crop stays where the border was in that capture.
struct CaptureFit {
    enum { HOLD_MS = 500 };        // sizes that disagree for this long are a real change of scale (DPI), not a resize
    struct Src { float l, t, r, b; };
    bool have = false, off = false;
    double kx = 1, ky = 1;         // capture pixels per screen pixel
    int mw = 0, mh = 0;            // capture size when they last agreed
    int in[4] = {0, 0, 0, 0};      // native border then: l, t, r, b, in screen pixels
    int ltw = 0, lth = 0, lfw = 0, lfh = 0;
    uint32_t offSince = 0;

    static bool close(int t, int f, double k) { return std::fabs(t - f * k) <= 2.0; }

    // tw, th: capture size; fw, fh: visible window size; ins: distance of the hole from the window's edges
    Src map(int tw, int th, int fw, int fh, const int ins[4], uint32_t now) {
        if (fw <= 0 || fh <= 0) return Src{0, 0, (float)tw, (float)th};
        const bool moved = tw != ltw || th != lth || fw != lfw || fh != lfh;
        ltw = tw; lth = th; lfw = fw; lfh = fh;
        const bool agree = (close(tw, fw, 1) && close(th, fh, 1)) || (have && close(tw, fw, kx) && close(th, fh, ky));
        if (!agree && have) {
            if (!off || moved) { off = true; offSince = now; }
            if (now - offSince < HOLD_MS) {
                int i[4];
                const bool same = tw == mw && th == mh;
                for (int k = 0; k < 4; k++) i[k] = same ? in[k] : std::max(in[k], ins[k]);
                Src s{(float)(i[0] * kx), (float)(i[1] * ky), (float)(tw - i[2] * kx), (float)(th - i[3] * ky)};
                if (s.r > s.l && s.b > s.t) return s;
            }
        }
        have = true; off = false;
        kx = (double)tw / fw; ky = (double)th / fh; mw = tw; mh = th;
        for (int k = 0; k < 4; k++) in[k] = ins[k];
        return Src{(float)(ins[0] * kx), (float)(ins[1] * ky), (float)((fw - ins[2]) * kx), (float)((fh - ins[3]) * ky)};
    }
    // the hold has run out and the picture has to be drawn once more
    bool due(uint32_t now) const { return off && now - offSince >= HOLD_MS; }
};

// ---- what to show for a window that has no captured content (yet)
//
// With the shield up, holes in the compositor's picture show the mirror window beneath it, never the real desktop.
enum Show { SHOW_PAINT, SHOW_WAIT, SHOW_HOLE };
struct ShowIn {
    bool have = false;             // there is captured content
    bool failed = false;           // the capture could not be started
    bool themed = false;
    bool ghost = false;            // a large click-through or invisible overlay: a hole for it would uncover everything
    uint32_t age = 0;              // ms since the window was first wanted
    int standIn = -1;              // ms since its mirror copy was registered, -1 = there is none
};
enum { SHOW_PATIENCE_MS = 700, STANDIN_READY_MS = 34 };

// Does the window need a copy in the mirror? A themed window is worth waiting for: its copy would show the native frame.
static inline bool needsStandIn(const ShowIn& s) {
    return !s.have && !s.ghost && !(s.themed && !s.failed && s.age < SHOW_PATIENCE_MS);
}
static inline Show decideShow(const ShowIn& s, bool shield) {
    if (s.have) return SHOW_PAINT;
    if (!shield) return SHOW_HOLE;
    if (!needsStandIn(s)) return SHOW_WAIT;
    return s.standIn >= STANDIN_READY_MS ? SHOW_HOLE : SHOW_WAIT; // a new copy shows nothing until DWM has composed it
}
