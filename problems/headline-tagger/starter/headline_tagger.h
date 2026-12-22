#pragma once
#include <string>
#include <string_view>
#include <vector>

class HeadlineTagger {
public:
    // name: the name as it appears in headlines, one or more words
    // ticker: the short name at the exchange
    void add(std::string_view name, std::string ticker) {
        (void)name;
        (void)ticker;
    }

    // The tickers of all companies in this headline
    std::vector<std::string> tags(std::string_view headline) const {
        (void)headline;
        return {};
    }
};
