#pragma once
#include <algorithm>
#include <cmath>

namespace mz {
    // Tek tick'in uzunlugu. timeWarp < 1 iken oyun da adimi kisaltiyor, ayni davranisi koruyoruz.
    inline double tickStep(double timeWarp, double tps) {
        return std::min(timeWarp, 1.0) / tps;
    }

    // Kasmada "spiral of death" olmasin diye kare basina tick siniri (~100 ms oyun suresi).
    inline int maxTicksPerFrame(double tps, double speed) {
        return std::max(8, static_cast<int>(std::ceil(tps * 0.1 * std::max(1.0, speed))));
    }

    // Biriken sureyi tick'lere boler. Adim HER tick icin yeniden sorulur: boylece timewarp trigger'i
    // karenin ortasinda calissa bile sonuc FPS'e bagli olmaz.
    //   step() -> double            siradaki tick'in uzunlugu
    //   tick(step, isLast) -> bool  false donerse dongu kesilir (oyun duraklatildi vb.)
    template <class StepFn, class TickFn>
    int runTicks(double& accumulator, int maxTicks, StepFn&& step, TickFn&& tick) {
        int done = 0;
        while (done < maxTicks) {
            double const s = step();
            if (!(s > 0.0) || accumulator < s * 0.5) return done;

            bool const isLast = done + 1 >= maxTicks || accumulator - s < s * 0.5;
            accumulator -= s;
            ++done;
            if (!tick(s, isLast)) return done;
        }
        // Sinira takildik: yetisemedigimiz sureyi at, bir sonraki kareye borc birakma.
        accumulator = std::min(accumulator, 0.0);
        return done;
    }
}
