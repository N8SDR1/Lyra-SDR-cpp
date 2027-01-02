// CwSwrDwell: SWR check on CW that the radio keys itself.
#include "tx/CwSwrDwell.h"
#include <cstdio>
using lyra::tx::CwSwrDwell;
static int fails = 0;
#define CHECK(c, m) do { bool ok_ = (c); std::printf("%s  %s\n", ok_ ? "ok  " : "FAIL", m); if (!ok_) ++fails; } while (0)

// Reflected power that gives this SWR.
static double rev(double fwd, double swr) { const double r = (swr - 1) / (swr + 1); return fwd * r * r; }

int main() {
    double swr = 0;
    auto run = [&](CwSwrDwell &d, double f, double r) { return d.tick(f, r, 5.0, 1.0, 0.3, 4, &swr); };
    {   // dits: one reading on, one in the gap
        CwSwrDwell d; int n = 0; bool hit = false;
        while (n < 20 && !hit) { hit = run(d, 5.0, rev(5.0, 9.0)); ++n; if (!hit) run(d, 0.0, 0.0); }
        CHECK(hit && n == 4, "bad SWR trips on the 4th dit, gaps do not reset it");
        CHECK(swr > 8.9 && swr < 9.1, "and reports the right ratio");
    }
    {   CwSwrDwell d; bool hit = false;
        for (int i = 0; i < 2000; ++i) hit |= run(d, i % 2 ? 5.0 : 0.0, i % 2 ? rev(5.0, 1.5) : 0.0);
        CHECK(!hit, "good SWR never trips"); }
    {   // falling edge: forward already down, reflected still the old value
        CwSwrDwell d; bool hit = false;
        for (int i = 0; i < 500; ++i) { hit |= run(d, 5.0, rev(5.0, 2.0)); hit |= run(d, 1.2, 1.1); hit |= run(d, 0.0, 1.1); }
        CHECK(!hit, "readings on an element's edge are ignored"); }
    {   // edges only between bad-free gaps: still must not add up
        CwSwrDwell d; bool hit = false; run(d, 5.0, 0.1);
        for (int i = 0; i < 20; ++i) hit |= run(d, 1.2, 1.1);
        CHECK(!hit, "a run of edges alone does not trip"); }
    {   CwSwrDwell d; bool hit = false;
        for (int i = 0; i < 3; ++i) hit |= run(d, 5.0, rev(5.0, 9.0));
        hit |= run(d, 5.0, rev(5.0, 1.3));
        for (int i = 0; i < 3; ++i) hit |= run(d, 5.0, rev(5.0, 9.0));
        CHECK(!hit, "one good reading starts the count again"); }
    {   CwSwrDwell d; bool hit = false; for (int i = 0; i < 200; ++i) run(d, 5.0, 0.1);
        for (int i = 0; i < 120 && !hit; ++i) hit = run(d, 1.5, rev(1.5, 9.0));
        CHECK(hit, "still works after the drive is turned well down"); }
    {   CwSwrDwell d; bool hit = false;
        for (int i = 0; i < 50; ++i) hit |= run(d, 0.0 / 1.0 * 0 + std::nan(""), 1.0);
        CHECK(!hit, "no telemetry: no trip"); }
    std::printf(fails ? "test_cw_swr: %d FAILED\n" : "test_cw_swr: ALL PASS\n", fails);
    return fails != 0;
}
