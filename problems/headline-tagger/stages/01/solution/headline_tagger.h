#pragma once
#include <algorithm>
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

// A trie in which every step is one word.
class HeadlineTagger {
public:
    void add(std::string_view name, std::string ticker) {
        const std::vector<std::string> words = split(name);
        if (words.empty()) return;
        Node* node = &root_;
        for (const std::string& word : words) {
            std::unique_ptr<Node>& next = node->next[word];
            if (!next) next = std::make_unique<Node>();
            node = next.get();
        }
        node->ticker = std::move(ticker);
    }

    std::vector<std::string> tags(std::string_view headline) const {
        const std::vector<std::string> words = split(headline);
        std::vector<std::string> result;
        for (std::size_t first = 0; first < words.size(); ++first) {
            const Node* node = &root_;
            for (std::size_t i = first; i < words.size(); ++i) {
                const auto next = node->next.find(words[i]);
                if (next == node->next.end()) break;
                node = next->second.get();
                if (!node->ticker.empty()) result.push_back(node->ticker);
            }
        }
        return result;
    }

private:
    struct Node {
        std::string ticker;  // empty if no name ends here
        std::unordered_map<std::string, std::unique_ptr<Node>> next;
    };

    static std::vector<std::string> split(std::string_view text) {
        std::vector<std::string> words;
        while (!text.empty()) {
            const std::size_t end = std::min(text.find(' '), text.size());
            words.emplace_back(text.substr(0, end));
            text.remove_prefix(std::min(end + 1, text.size()));
        }
        return words;
    }

    Node root_;
};
