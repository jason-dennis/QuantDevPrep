// Runs a strategy on some days and writes one JSON object per line.
//   program OUTPUT_FILE SEED...
// The strategy may print to the standard output, so the results go into a file.
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <string>

#include "score.h"

namespace {
void write_text(std::FILE* file, const std::string& text) {
    std::fputc('"', file);
    for (const char c : text) {
        if (c == '"' || c == '\\') std::fputc('\\', file);
        if (static_cast<unsigned char>(c) >= 0x20) std::fputc(c, file);
        else std::fputc(' ', file);
    }
    std::fputc('"', file);
}

void write_number(std::FILE* file, double value) {
    if (std::isfinite(value)) std::fprintf(file, "%.10g", value);
    else std::fputs("null", file);
}
}  // namespace

int main(int count, char** arguments) {
    if (count < 3) return 2;
    std::FILE* file = std::fopen(arguments[1], "w");
    if (!file) return 2;
    for (int i = 2; i < count; ++i) {
        const std::uint64_t seed = std::strtoull(arguments[i], nullptr, 10);
        std::fprintf(file, "{\"seed\":%llu", static_cast<unsigned long long>(seed));
        std::fflush(file);  // after a crash, the last line says which day it was
        const auto start = std::chrono::steady_clock::now();
        try {
            const qdp::DayResult day = run_day(seed);
            const std::chrono::duration<double, std::milli> time = std::chrono::steady_clock::now() - start;
            std::fputs(",\"result\":", file);
            write_number(file, day.result);
            std::fputs(",\"ms\":", file);
            write_number(file, time.count());
            std::fputs(",\"details\":{", file);
            for (std::size_t k = 0; k < day.details.size(); ++k) {
                if (k > 0) std::fputc(',', file);
                write_text(file, day.details[k].first);
                std::fputc(':', file);
                write_number(file, day.details[k].second);
            }
            std::fputs("},\"chart\":[", file);
            for (std::size_t k = 0; k < day.chart.size(); ++k) {
                if (k > 0) std::fputc(',', file);
                write_number(file, day.chart[k]);
            }
            std::fputs("]}\n", file);
        } catch (const std::exception& error) {
            std::fputs(",\"error\":", file);
            write_text(file, error.what());
            std::fputs("}\n", file);
            std::fclose(file);
            return 1;
        }
        std::fflush(file);
    }
    std::fclose(file);
    return 0;
}
