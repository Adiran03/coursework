#include <array>
#include <charconv>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>
#include <string_view>
#include <system_error>

constexpr int hoursPerScenario = 100'000;
constexpr double intrusionProbability = 0.02;
constexpr std::uint32_t defaultSeed = 42;

enum class Outcome { detected, missed, falseAlarm, quiet };

struct Counts {
    int detected = 0;
    int missed = 0;
    int falseAlarms = 0;
    int quiet = 0;
};

Outcome classify(bool intrusion, bool signal) {
    if (intrusion) {
        return signal ? Outcome::detected : Outcome::missed;
    }
    return signal ? Outcome::falseAlarm : Outcome::quiet;
}

Counts simulate(int hours, double intrusionRate, double detectionRate,
                double falseAlarmRate, std::mt19937& engine) {
    std::bernoulli_distribution intrusionOccurs(intrusionRate);
    std::bernoulli_distribution detectsIntrusion(detectionRate);
    std::bernoulli_distribution raisesFalseAlarm(falseAlarmRate);
    Counts counts;

    for (int hour = 0; hour < hours; ++hour) {
        const bool intrusion = intrusionOccurs(engine);
        const bool signal = intrusion ? detectsIntrusion(engine) : raisesFalseAlarm(engine);

        switch (classify(intrusion, signal)) {
            case Outcome::detected:   ++counts.detected; break;
            case Outcome::missed:     ++counts.missed; break;
            case Outcome::falseAlarm: ++counts.falseAlarms; break;
            case Outcome::quiet:      ++counts.quiet; break;
        }
    }
    return counts;
}

bool runChecks() {
    struct TestCase {
        bool intrusion;
        bool signal;
        Outcome expected;
        Counts expectedCounts;
    };
    const std::array<TestCase, 4> cases{{
        {true,  true,  Outcome::detected,   {1, 0, 0, 0}},
        {true,  false, Outcome::missed,     {0, 1, 0, 0}},
        {false, true,  Outcome::falseAlarm, {0, 0, 1, 0}},
        {false, false, Outcome::quiet,      {0, 0, 0, 1}},
    }};
    std::mt19937 engine(defaultSeed);
    bool allPassed = true;

    for (const auto& test : cases) {
        const double intrusionRate = test.intrusion ? 1.0 : 0.0;
        const double detectionRate = test.intrusion && test.signal ? 1.0 : 0.0;
        const double falseAlarmRate = !test.intrusion && test.signal ? 1.0 : 0.0;
        const Counts counts = simulate(1, intrusionRate, detectionRate, falseAlarmRate, engine);
        const Counts& expected = test.expectedCounts;
        const bool passed = classify(test.intrusion, test.signal) == test.expected
            && counts.detected == expected.detected && counts.missed == expected.missed
            && counts.falseAlarms == expected.falseAlarms && counts.quiet == expected.quiet;
        std::cout << "intrusion=" << test.intrusion << ", signal=" << test.signal
                  << ": " << (passed ? "PASS" : "FAIL") << '\n';
        allPassed = allPassed && passed;
    }
    return allPassed;
}

int main(int argc, char* argv[]) {
    if (argc == 2 && std::string_view(argv[1]) == "--self-test") {
        return runChecks() ? 0 : 1;
    }

    auto seed = defaultSeed;
    if (argc == 3 && std::string_view(argv[1]) == "--seed") {
        const std::string_view value(argv[2]);
        const auto end = value.data() + value.size();
        const auto result = std::from_chars(value.data(), end, seed);
        if (result.ec != std::errc{} || result.ptr != end) {
            std::cerr << "Seed must be an integer from 0 to 4294967295.\n";
            return 2;
        }
    } else if (argc != 1) {
        std::cerr << "Usage: sensor [--seed N | --self-test]\n";
        return 2;
    }

    std::mt19937 engine(seed);
    constexpr std::array<double, 3> detectionRates{0.70, 0.85, 0.95};
    constexpr std::array<double, 3> falseAlarmRates{0.005, 0.02, 0.05};
    std::cout << "detection_pct,false_alarm_pct,hours,detected,missed,false_alarms,quiet,true_signal_pct\n";
    std::cout << std::fixed << std::setprecision(2);

    for (const double detectionRate : detectionRates) {
        for (const double falseAlarmRate : falseAlarmRates) {
            const auto counts = simulate(hoursPerScenario, intrusionProbability,
                                         detectionRate, falseAlarmRate, engine);
            const int signals = counts.detected + counts.falseAlarms;
            std::cout << 100 * detectionRate << ',' << 100 * falseAlarmRate << ','
                      << hoursPerScenario << ',' << counts.detected << ',' << counts.missed
                      << ',' << counts.falseAlarms << ',' << counts.quiet << ',';
            if (signals > 0) {
                std::cout << 100.0 * counts.detected / signals;
            }
            std::cout << '\n';
        }
    }
    return std::cout ? 0 : 1;
}
