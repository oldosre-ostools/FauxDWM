// Checks for fxfit.h. Build and run: g++ -std=c++17 -I. h/fittest.cpp -o fittest && ./fittest
#include "fxfit.h"
#include <cstdio>
static int bad;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); bad++; } } while (0)
static bool is(CaptureFit::Src s, double l, double t, double r, double b) {
    auto n = [](double x, double y) { return std::fabs(x - y) < 0.51; };
    bool ok = n(s.l, l) && n(s.t, t) && n(s.r, r) && n(s.b, b);
    if (!ok) printf("  got %.1f %.1f %.1f %.1f\n", s.l, s.t, s.r, s.b);
    return ok;
}
int main() {
    const int norm[4] = {1, 31, 1, 1}, maxi[4] = {0, 23, 0, 0};
    { // steady; then maximized before the new capture arrives: the old border stays cut off
        CaptureFit f;
        CHECK(is(f.map(800, 600, 800, 600, norm, 0), 1, 31, 799, 599));
        CHECK(is(f.map(800, 600, 1920, 1040, maxi, 10), 1, 31, 799, 599));
        CHECK(is(f.map(1920, 1040, 1920, 1040, maxi, 30), 0, 23, 1920, 1040));
    }
    { // the capture arrives before the new size is known
        CaptureFit f;
        f.map(800, 600, 800, 600, norm, 0);
        CHECK(is(f.map(400, 300, 800, 600, norm, 5), 1, 31, 399, 299));
        CHECK(is(f.map(400, 300, 400, 300, norm, 9), 1, 31, 399, 299));
    }
    { // a DPI-scaled program: captured at half size, steadily, also through a resize
        CaptureFit f;
        const int s[4] = {2, 60, 2, 2};
        CHECK(is(f.map(400, 300, 800, 600, s, 0), 1, 30, 399, 299));
        CHECK(is(f.map(400, 300, 1000, 800, s, 10), 1, 30, 399, 299));
        CHECK(is(f.map(500, 400, 1000, 800, s, 20), 1, 30, 499, 399));
    }
    { // a real change of scale is accepted once it has lasted; a long resize never counts as one
        CaptureFit f;
        f.map(800, 600, 800, 600, norm, 0);
        for (int i = 1; i <= 100; i++) f.map(800 + i * 10 - 10, 600, 800 + i * 10, 600, norm, i * 16);
        CHECK(f.kx == 1.0);
        const int s[4] = {2, 60, 2, 2};
        f.map(400, 300, 800, 600, s, 5000); CHECK(f.off && !f.due(5400) && f.due(5500));
        CHECK(is(f.map(400, 300, 800, 600, s, 5500), 1, 30, 399, 299)); CHECK(!f.off);
    }
    { CaptureFit f; f.map(800, 600, 800, 600, norm, 0); CaptureFit::Src s = f.map(2, 2, 800, 600, norm, 1); CHECK(s.r > s.l && s.b > s.t); }

    ShowIn w; w.themed = true;
    CHECK(decideShow(w, true) == SHOW_WAIT && !needsStandIn(w));   // opening: never the native frame
    CHECK(decideShow(w, false) == SHOW_HOLE);                      // no shield: as before
    w.age = 700; CHECK(needsStandIn(w) && decideShow(w, true) == SHOW_WAIT);
    w.standIn = 34; CHECK(decideShow(w, true) == SHOW_HOLE);       // gave up waiting: the window must stay visible
    w.age = 0; w.failed = true; CHECK(decideShow(w, true) == SHOW_HOLE);
    w.have = true; CHECK(decideShow(w, true) == SHOW_PAINT);
    ShowIn m; CHECK(needsStandIn(m) && decideShow(m, true) == SHOW_WAIT); m.standIn = 40; CHECK(decideShow(m, true) == SHOW_HOLE);
    ShowIn g; g.ghost = true; g.failed = true; g.standIn = 99; CHECK(decideShow(g, true) == SHOW_WAIT);
    puts(bad ? "FAILED" : "all ok");
    return bad != 0;
}
