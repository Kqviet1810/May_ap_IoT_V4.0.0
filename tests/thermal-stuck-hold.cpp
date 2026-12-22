// Log of 22/12/2026 (MAP-441BF6E051D0): 36.3 of 37.4 degC for 46 minutes, request about 53 %, hold frozen at 16 % while the oven needed about 52 %.
// The error (1.1) was just over the observer's distance gate (2 x farBand = 1.01), so hold could never be learned and the phantom heat "in flight" kept
// the request flat. Replayed here: PV held at 36.3 long enough for the state to settle, then released on an integrator-with-delay oven.
#include <cmath>
#include <cstdio>
#include <deque>
#include "../MAYAP_INDUSTRIAL_v1_0_0/thermal_v3.h"

static int failures = 0;
static void run(float holdAt363) {
  thermalv3::Controller c;
  c.seedKAir(8.0e-5f);
  c.seedHold(16.0f, 0U);
  std::deque<float> pipe(150U, holdAt363);
  float pv = 36.3f, u = 0.0f, highest = 0.0f;
  int reached = -1;
  auto second = [&](float reading) {
    thermalv3::Input in;
    in.pv = reading; in.sp = 37.4f; in.permit = true; in.capPct = 100.0f; in.dtS = 0.1f;
    for (int k = 0; k < 10; ++k) u = c.step(in).powerPct;
    pipe.push_back(u);
    const float arrived = pipe.front();
    pipe.pop_front();
    return arrived;
  };
  for (int s = 0; s < 3600; ++s) second(36.3f);
  for (int s = 0; s < 3 * 3600; ++s) {
    const float arrived = second(std::round(pv * 100.0f) / 100.0f);
    pv += 8.0e-5f * (arrived - holdAt363 * (pv - 28.0f) / 8.3f);
    if (reached < 0 && pv >= 37.3f) reached = s;
    if (pv > highest) highest = pv;
  }
  const bool ok = reached >= 0 && reached <= 3600 && highest <= 37.8f && std::fabs(pv - 37.4f) <= 0.1f;
  std::printf("%s hold %.0f %%: 37.3 after %d s, highest %.2f, end %.2f, hold estimate %.0f %%\n",
              ok ? "PASS" : "FAIL", holdAt363, reached, highest, pv, c.pHold());
  if (!ok) ++failures;
}
int main() {
  for (float hold : {45.0f, 52.0f, 52.5f, 60.0f, 70.0f}) run(hold);
  return failures ? 1 : 0;
}
