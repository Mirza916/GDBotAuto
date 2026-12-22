#include "MacroJson.hpp"
#include <cmath>

using namespace geode;

namespace mz {
    namespace {
        constexpr int kFormat = 1;
        constexpr size_t kMaxEntries = 5'000'000;
    }

    std::string macroToJson(Macro const& macro) {
        auto root = matjson::Value::object();
        root.set("format", kFormat);
        root.set("name", macro.name);
        root.set("level", macro.levelName);
        root.set("levelID", macro.levelID);
        root.set("tps", macro.tps);
        // 64 bit seed double'a yuvarlanmasin diye metin olarak yazilir.
        root.set("seed", std::to_string(macro.seed));
        root.set("start", macro.start);
        root.set("length", macro.length);

        auto inputs = matjson::Value::array();
        for (auto const& i : macro.inputs) {
            auto row = matjson::Value::array();
            row.push(i.tick);
            row.push(static_cast<int>(i.button));
            row.push(i.player2 ? 1 : 0);
            row.push(i.down ? 1 : 0);
            inputs.push(std::move(row));
        }
        root.set("inputs", std::move(inputs)); // [tick, tus, p2, basili]

        auto timeline = matjson::Value::array();
        for (auto const& mark : macro.timeline) {
            auto row = matjson::Value::array();
            row.push(mark.tick);
            row.push(mark.time);
            timeline.push(std::move(row));
        }
        root.set("timeline", std::move(timeline)); // [tick, bolum suresi], StartPos icin

        return root.dump(matjson::NO_INDENTATION);
    }

    Result<Macro> macroFromJson(std::string_view text) {
        GEODE_UNWRAP_INTO(auto root, matjson::parse(text));
        if (!root.isObject()) return Err("makro dosyasi degil");

        GEODE_UNWRAP_INTO(int format, root.get<int>("format"));
        if (format != kFormat) return Err("desteklenmeyen makro surumu");

        Macro macro;
        macro.name = root.get<std::string>("name").unwrapOr("");
        macro.levelName = root.get<std::string>("level").unwrapOr("");
        macro.levelID = root.get<int>("levelID").unwrapOr(0);

        GEODE_UNWRAP_INTO(macro.tps, root.get<double>("tps"));
        if (!std::isfinite(macro.tps) || macro.tps < kBaseTps || macro.tps > kMaxTps) {
            return Err("TPS desteklenen aralikta degil");
        }

        auto const seed = root.get<std::string>("seed").unwrapOr("0");
        for (char c : seed) {
            if (c < '0' || c > '9') return Err("seed bozuk");
            macro.seed = macro.seed * 10 + static_cast<uint64_t>(c - '0');
        }

        GEODE_UNWRAP_INTO(macro.length, root.get<uint32_t>("length"));
        macro.legacy = !root.contains("start");
        if (!macro.legacy) {
            GEODE_UNWRAP_INTO(macro.start, root.get<uint32_t>("start"));
        }

        GEODE_UNWRAP_INTO(auto const& inputs, root.get("inputs"));
        if (!inputs.isArray() || inputs.size() > kMaxEntries) return Err("input listesi bozuk");
        macro.inputs.reserve(inputs.size());
        for (auto const& row : inputs) {
            Input i;
            GEODE_UNWRAP_INTO(i.tick, row.get<uint32_t>(0));
            GEODE_UNWRAP_INTO(int button, row.get<int>(1));
            GEODE_UNWRAP_INTO(int player2, row.get<int>(2));
            GEODE_UNWRAP_INTO(int down, row.get<int>(3));
            if (button < 1 || button > 3) return Err("bilinmeyen tus");
            if (!macro.inputs.empty() && i.tick < macro.inputs.back().tick) return Err("input sirasi bozuk");
            i.button = static_cast<uint8_t>(button);
            i.player2 = player2 != 0;
            i.down = down != 0;
            macro.inputs.push_back(i);
        }

        if (root.contains("timeline")) {
            auto const& timeline = root["timeline"];
            if (!timeline.isArray() || timeline.size() > kMaxEntries) return Err("zaman cizgisi bozuk");
            for (auto const& row : timeline) {
                TimeMark mark;
                GEODE_UNWRAP_INTO(mark.tick, row.get<uint32_t>(0));
                GEODE_UNWRAP_INTO(mark.time, row.get<double>(1));
                if (!std::isfinite(mark.time)) return Err("zaman cizgisi bozuk");
                if (!macro.timeline.empty() && mark.tick <= macro.timeline.back().tick) return Err("zaman cizgisi bozuk");
                macro.timeline.push_back(mark);
            }
        }

        return Ok(std::move(macro));
    }

    std::string safeFileName(std::string_view name) {
        std::string out;
        for (char c : name) {
            bool const ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                c == ' ' || c == '_' || c == '-';
            out.push_back(ok ? c : '_');
            if (out.size() == 48) break;
        }
        while (!out.empty() && out.back() == ' ') out.pop_back();
        out.erase(0, std::min(out.find_first_not_of(' '), out.size()));
        return out.empty() ? "makro" : out;
    }
}
