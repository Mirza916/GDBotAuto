// Oyunsuz cekirdek testi. Derlemek icin: tests/run.sh
#include "../src/core/Engine.hpp"
#include "../src/core/MacroJson.hpp"
#include "../src/core/Seed.hpp"
#include "../src/core/TickClock.hpp"
#include <cstdio>
#include <cstdlib>
#include <random>

using namespace mz;

static int g_checks = 0;
#define CHECK(x) do { ++g_checks; if (!(x)) { std::printf("HATA %s:%d  %s\n", __FILE__, __LINE__, #x); std::exit(1); } } while (0)

// GD'ye benzer sahte oyun: kup + yercekimi, zipla tusu. timeWarp belli bir x'te degisir.
struct FakeGame {
    double x = 0, y = 0, vy = 0, warp = 1;
    bool held = false;
    std::vector<double> trail;

    void button(bool down) { held = down; if (down && y == 0) vy = 11; }
    void step(double dt) {
        double const d = dt * 60;
        if (held && y == 0) vy = 11;
        vy -= 0.9 * d; y += vy * d; x += 5.77 * d;
        if (y < 0) { y = 0; vy = 0; }
        if (x > 300 && x < 700) warp = 0.4; else if (x >= 700) warp = 1.7; 
        trail.push_back(y);
    }
};

template <class InputFn>
FakeGame simulate(Engine& e, double tps, uint32_t ticks, unsigned seed, double fps, InputFn&& user) {
    FakeGame g;
    std::mt19937 rng(seed);
    std::uniform_real_distribution<double> jitter(0.3, 1.9);
    double acc = 0;
    while (e.tick() < ticks) {
        user(rng);
        acc += jitter(rng) / fps * g.warp;
        runTicks(acc, maxTicksPerFrame(tps, 1), [&] { return tickStep(g.warp, tps); }, [&](double s, bool) {
            for (auto const& i : e.beginTick()) if (!i.player2 && i.button == 1) g.button(i.down);
            g.step(s);
            e.endTick();
            return e.tick() < ticks;
        });
    }
    return g;
}

static void testDeterminism() {
    for (double tps : { 240.0, 360.0, 480.0, 1000.0, 1920.0 }) {
        for (unsigned seed = 1; seed <= 20; ++seed) {
            Engine e;
            Macro meta; meta.tps = tps;
            e.startRecording(meta);
            bool down = false;
            auto const ticks = static_cast<uint32_t>(tps * 6);
            auto rec = simulate(e, tps, ticks, seed, 60, [&](std::mt19937& r) {
                if (r() % 7 == 0) { down = !down; e.userInput(1, false, down); }
            });
            Macro m = e.macro();
            e.stop();
            CHECK(m.length == ticks);
            CHECK(m.inputs.size() > 10);

            // Farkli FPS, farkli kare suresi, ustelik oyuncu rastgele tuslara basiyor.
            for (double fps : { 37.0, 144.0, 900.0 }) {
                e.startPlaying(m);
                auto play = simulate(e, tps, ticks, seed * 97 + 5, fps, [&](std::mt19937& r) {
                    if (r() % 3 == 0) e.userInput(1, false, r() % 2);
                });
                CHECK(play.trail == rec.trail); // bit bit ayni
                CHECK(e.finished());
            }
        }
    }
}

static void testClock() {
    // Uzun vadede dogru TPS
    for (double fps : { 60.0, 144.0, 1000.0 }) {
        double acc = 0; int n = 0;
        for (int i = 0; i < static_cast<int>(fps) * 10; ++i) {
            acc += 1.0 / fps;
            n += runTicks(acc, 1000, [] { return tickStep(1, 480); }, [](double, bool) { return true; });
        }
        CHECK(std::abs(n - 4800) <= 1);
    }
    // Her karede tam bir "son tick"
    double acc = 0.02; int last = 0, total = 0;
    runTicks(acc, 100, [] { return tickStep(1, 240); }, [&](double, bool l) { last += l; ++total; return true; });
    CHECK(total == 5 && last == 1);
    // Donma sonrasi borc birikmez
    acc = 30.0;
    CHECK(runTicks(acc, 24, [] { return tickStep(1, 240); }, [](double, bool) { return true; }) == 24);
    CHECK(acc <= 0);
    // timeWarp 0 sonsuz donguye girmez
    acc = 1;
    CHECK(runTicks(acc, 24, [] { return tickStep(0, 240); }, [](double, bool) { return true; }) == 0);
    // Oyunun kendi formulu: tick basina tam 1 fizik adimi cikmali
    for (double tps = kBaseTps; tps <= kMaxTps; tps += 1) for (float warp : { 0.1f, 0.5f, 1.f, 2.f }) {
        float const dt = static_cast<float>(tickStep(warp, tps));
        int const steps = static_cast<int>(std::fmax(1.f, std::round(static_cast<float>(dt * 60.0 / std::fmin(warp, 1.f)) * 4.f)));
        CHECK(steps == 1);
    }
}

static void tickN(Engine& e, int n) { for (int i = 0; i < n; ++i) { e.beginTick(); e.endTick(); } }

static void testPractice() {
    Engine e;
    e.startRecording({});
    tickN(e, 10);
    e.userInput(1, false, true);   // tick 10: bas
    tickN(e, 10);                  // checkpoint tick 20, tus basili
    uint32_t const cp = e.tick();
    tickN(e, 5);
    e.userInput(1, false, false);  // tick 25: birak
    tickN(e, 5);                   // oldu
    e.rewind(cp);
    CHECK(e.tick() == 20);
    CHECK(e.macro().inputs.size() == 1);
    auto in = e.beginTick();       // makroda basiliydi ama oyuncu birakti -> release kaydedilmeli
    CHECK(in.size() == 1 && !in[0].down && in[0].tick == 20);
    e.endTick();
    CHECK(e.macro().length == 21);

    // Basili tutarak checkpoint'e donus: release + press
    e.userInput(1, false, true);
    tickN(e, 4);
    e.rewind(23);
    in = e.beginTick();
    CHECK(in.size() == 2 && !in[0].down && in[1].down);
    e.endTick();

    // Oynatirken checkpoint: basili tus geri verilir, sonraki input kacmaz
    Macro m;
    m.length = 100;
    m.inputs = { { 5, 1, false, true }, { 50, 1, false, false } };
    e.startPlaying(m);
    tickN(e, 60);
    e.rewind(30);
    in = e.beginTick();
    CHECK(in.size() == 1 && in[0].down);
    e.endTick();
    int releases = 0;
    while (e.tick() < 100) { for (auto& i : e.beginTick()) releases += !i.down; e.endTick(); }
    CHECK(releases == 1 && e.finished());
}

static void testReset() {
    Engine e;
    e.startRecording({});
    e.userInput(1, false, true);
    tickN(e, 30);
    e.reset(); // basili tutarken oldu
    CHECK(e.macro().inputs.empty() && e.macro().length == 0);
    auto in = e.beginTick();
    CHECK(in.size() == 1 && in[0].down && in[0].tick == 0);
    e.userInput(9, false, true); // gecersiz tus
    CHECK(e.beginTick().empty());
}

static void testClear() {
    Macro m;
    m.length = 100;
    m.inputs = { { 0, 1, false, true }, { 50, 1, false, false } };
    Engine e;
    e.startPlaying(m);
    tickN(e, 20);
    e.clear();
    CHECK(!e.active() && e.macro().empty() && e.macro().inputs.empty());
    for (int attempt = 0; attempt < 3; ++attempt) { // sonraki denemelerde de click gelmemeli
        e.reset();
        for (int i = 0; i < 100; ++i) { CHECK(e.beginTick().empty()); e.endTick(); }
    }
    e.startRecording({}); // ardindan kayit normal calisir
    e.userInput(1, false, true);
    CHECK(e.beginTick().size() == 1);
}

static void testJson() {
    Macro m;
    m.name = "Stereo \"Madness\""; m.levelName = "Test\n1"; m.levelID = 128; m.tps = 480; m.length = 999;
    m.seed = 18446744073709551615ull;
    m.inputs = { { 0, 1, false, true }, { 7, 3, true, true }, { 7, 1, false, false } };
    auto back = macroFromJson(macroToJson(m));
    CHECK(back.isOk());
    auto b = back.unwrap();
    CHECK(b.name == m.name && b.levelName == m.levelName && b.levelID == 128 && b.tps == 480);
    CHECK(b.seed == m.seed && b.length == 999 && b.inputs == m.inputs);
    CHECK(macroToJson(m).find("sync") == std::string::npos); // dosyada konum verisi yok

    auto bad = [](std::string_view s) { return macroFromJson(s).isErr(); };
    CHECK(bad(""));
    CHECK(bad("[]"));
    CHECK(bad("{}"));
    CHECK(bad(R"({"format":2,"tps":240,"length":1,"inputs":[]})"));
    CHECK(bad(R"({"format":1,"tps":60,"length":1,"inputs":[]})"));
    CHECK(bad(R"({"format":1,"tps":1e300,"length":1,"inputs":[]})"));
    CHECK(bad(R"({"format":1,"tps":240,"length":1,"inputs":[[1,9,0,1]]})"));
    CHECK(bad(R"({"format":1,"tps":240,"length":1,"inputs":[[5,1,0,1],[2,1,0,0]]})"));
    CHECK(bad(R"({"format":1,"tps":240,"length":1,"inputs":[[5]]})"));
    CHECK(!bad(R"({"format":1,"tps":240,"length":1,"inputs":[]})"));

    CHECK(safeFileName("../../etc/passwd") == "______etc_passwd");
    CHECK(safeFileName("  Acheron 480  ") == "Acheron 480");
    CHECK(safeFileName("") == "makro" && safeFileName("   ") == "makro");
}

// GameToolbox::fast_rand'in aynisi (LCG)
struct FakeRng {
    uint64_t state = 0;
    double next() { state = state * 214013 + 2531011; return (state >> 16 & 32767) / 32767.0; }
};

static void testSeed() {
    std::mt19937 noise(3);
    for (uint64_t seed : { 0ull, 1ull, 2ull, 4294967295ull }) {
        FakeRng a, b;
        double sum = 0, previous = -1; int repeats = 0;
        for (uint32_t tick = 0; tick < 20000; ++tick) {
            a.state = mixSeed(seed, tick);
            b.state = mixSeed(seed, tick);
            double const roll = a.next();
            CHECK(roll == b.next());
            // Efektler iki calistirmada farkli miktarda sayi cekse de sonuc degismemeli.
            for (unsigned i = noise() % 5; i; --i) a.next();
            for (unsigned i = noise() % 5; i; --i) b.next();
            sum += roll; repeats += roll == previous; previous = roll;
        }
        CHECK(std::abs(sum / 20000 - 0.5) < 0.02); // dengeli dagilim
        CHECK(repeats < 10);
    }
    CHECK(mixSeed(1, 0) != mixSeed(2, 0) && mixSeed(1, 0) != mixSeed(1, 1));
}

int main() {
    testClock(); testSeed(); testDeterminism(); testPractice(); testReset(); testClear(); testJson();
    std::printf("TAMAM: %d kontrol gecti\n", g_checks);
}
