#include <string>
#include <vector>

#include "bench.h"
#include "headline_tagger.h"

BENCH("200,000 headlines of 10 words, 20,000 companies") {
    HeadlineTagger tagger;
    for (int i = 0; i < 20'000; ++i) tagger.add("Company " + std::to_string(i), "T" + std::to_string(i));
    std::vector<std::string> headlines;
    for (int i = 0; i < 1'000; ++i)
        headlines.push_back("Shares of Company " + std::to_string(i * 17) + " rise after a very good year");
    bench.run(200'000, [&](std::size_t i) { qdp::keep(tagger.tags(headlines[i % headlines.size()])); });
}
