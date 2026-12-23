#include <random>
#include <string>

#include "test.h"
#include "trade_log.h"

TEST(RandomTexts) {
    std::mt19937 random(8);
    for (int round = 0; round < 150; ++round) {
        std::string text;
        const auto lines = random() % 40;
        for (unsigned i = 0; i < lines; ++i) {
            if (random() % 8 == 0) text += std::string(random() % 200, 'x');
            if (random() % 6) text += "S" + std::to_string(random() % 4) + ";" + std::to_string(random() % 30) + ";3";
            text += '\n';
        }
        if (random() % 2 && !text.empty()) text.pop_back();
        for (const std::size_t threads : {1u, 2u, 3u, 7u}) CHECK(summarize_parallel(text, threads) == summarize(text));
    }
}

TEST(LargeText) {
    std::string text;
    for (int i = 0; i < 400'000; ++i) text += "S" + std::to_string(i % 90) + ";" + std::to_string(i % 70) + ".5;" + std::to_string(i % 9) + "\n";
    CHECK(summarize_parallel(text, 4) == summarize(text));
}
