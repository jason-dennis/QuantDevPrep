#pragma once
#include <algorithm>
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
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
        std::unordered_set<std::string_view> known;
        for (std::size_t first = 0; first < words.size(); ++first) {
            const Node* node = &root_;
            for (std::size_t i = first; i < words.size(); ++i) {
                const auto next = node->next.find(words[i]);
                if (next == node->next.end()) break;
                node = next->second.get();
                if (!node->ticker.empty() && known.insert(node->ticker).second)
                    result.push_back(node->ticker);
            }
        }
        return result;
    }

    // Only the longest names. Names inside of them are ignored.
    std::vector<std::string> main_tags(std::string_view headline) const {
        const std::vector<std::string> words = split(headline);
        std::vector<std::string> result;
        std::unordered_set<std::string_view> known;
        for (std::size_t first = 0; first < words.size();) {
            const Node* node = &root_;
            const Node* longest = nullptr;
            std::size_t after = first + 1;
            for (std::size_t i = first; i < words.size(); ++i) {
                const auto next = node->next.find(words[i]);
                if (next == node->next.end()) break;
                node = next->second.get();
                if (node->ticker.empty()) continue;
                longest = node;
                after = i + 1;
            }
            if (longest && known.insert(longest->ticker).second) result.push_back(longest->ticker);
            first = after;
        }
        return result;
    }

    bool remove(std::string_view name) {
        const std::vector<std::string> words = split(name);
        std::vector<Node*> path{&root_};
        for (const std::string& word : words) {
            const auto next = path.back()->next.find(word);
            if (next == path.back()->next.end()) return false;
            path.push_back(next->second.get());
        }
        if (path.back()->ticker.empty()) return false;
        path.back()->ticker.clear();
        // Remove nodes that lead to no name any more, from the end to the beginning.
        for (std::size_t i = words.size(); i > 0; --i) {
            if (!path[i]->ticker.empty() || !path[i]->next.empty()) break;
            path[i - 1]->next.erase(words[i - 1]);
        }
        return true;
    }

private:
    struct Node {
        std::string ticker;  // empty if no name ends here
        std::unordered_map<std::string, std::unique_ptr<Node>> next;
    };

    // Independent of the settings of the computer, and safe for every char
    static bool is_letter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
    static bool is_part_of_word(char c) { return is_letter(c) || (c >= '0' && c <= '9'); }
    static char lower(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; }

    static std::vector<std::string> split(std::string_view text) {
        std::vector<std::string> words;
        for (std::size_t i = 0; i < text.size();) {
            if (!is_part_of_word(text[i])) {
                ++i;
                continue;
            }
            std::size_t end = i;
            while (end < text.size() && is_part_of_word(text[end])) ++end;
            std::string word(text.substr(i, end - i));
            std::transform(word.begin(), word.end(), word.begin(), lower);
            words.push_back(std::move(word));
            i = end;
            // Skip the 's of a word.
            const bool possessive = text.size() - i >= 2 && text[i] == '\'' && lower(text[i + 1]) == 's' &&
                                    (text.size() - i == 2 || !is_part_of_word(text[i + 2]));
            if (possessive) i += 2;
        }
        return words;
    }

    Node root_;
};
