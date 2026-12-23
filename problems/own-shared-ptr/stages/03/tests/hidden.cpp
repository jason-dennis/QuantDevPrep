#include <atomic>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

#include "shared_ptr.h"
#include "test.h"

namespace {
// Joins in its destructor, like std::jthread, which is not in every standard library yet.
class Thread {
public:
    template <class Function>
    explicit Thread(Function function) : thread_(std::move(function)) {}
    Thread(Thread&&) noexcept = default;
    ~Thread() {
        if (thread_.joinable()) thread_.join();
    }
    void join() { thread_.join(); }

private:
    std::thread thread_;
};
}  // namespace

namespace {
std::atomic<int> alive = 0;
struct Counted {
    explicit Counted(int v) : value(v) {
        if (v < 0) throw std::runtime_error("negative");
        ++alive;
    }
    ~Counted() {
        --alive;
        value = -1;
    }
    int value;
};
struct alignas(128) Wide {
    char c = 'w';
};
}  // namespace

TEST(LockAgainstTheLastOwner) {
    std::atomic<int> mistakes = 0;
    for (int round = 0; round < 1'500; ++round) {
        auto owner = make_shared_ptr<Counted>(7);
        std::atomic<bool> go = false;
        std::vector<Thread> threads;
        for (int t = 0; t < 2; ++t)
            threads.emplace_back([weak = WeakPtr<Counted>(owner), &go, &mistakes] {
                while (!go) std::this_thread::yield();
                for (int i = 0; i < 20; ++i)
                    if (const auto p = weak.lock())
                        if (p->value != 7 || alive < 1) ++mistakes;
            });
        go = true;
        owner.reset();
        threads.clear();
        if (alive != 0) ++mistakes;
    }
    CHECK_EQ(mistakes.load(), 0);
}

TEST(LockExactlyAtTheEnd) {
    constexpr int kRounds = 100'000;
    std::vector<SharedPtr<Counted>> owners;
    std::vector<WeakPtr<Counted>> watchers;
    for (int i = 0; i < kRounds; ++i) {
        owners.push_back(make_shared_ptr<Counted>(7));
        watchers.push_back(owners.back());
    }
    // Both threads meet before each object, so that reset and lock happen at the same moment.
    std::atomic<int> first = -1, second = -1;
    const auto meet = [](std::atomic<int>& mine, const std::atomic<int>& other, int i) {
        mine = i;
        for (int spins = 0; other < i; ++spins)
            if (spins > 1'000) std::this_thread::yield();
    };
    int mistakes = 0;
    {
        Thread resetting([&] {
            for (int i = 0; i < kRounds; ++i) {
                meet(first, second, i);
                owners[static_cast<std::size_t>(i)].reset();
            }
        });
        for (int i = 0; i < kRounds; ++i) {
            meet(second, first, i);
            for (int k = 0; k < 3; ++k)
                if (const auto p = watchers[static_cast<std::size_t>(i)].lock())
                    if (p->value != 7) ++mistakes;
        }
    }
    CHECK_EQ(mistakes, 0);
    CHECK_EQ(alive.load(), 0);
}

TEST(TheLastOwnerSeesEverything) {
    struct Data {
        std::vector<int>* result;
        std::vector<int> parts = std::vector<int>(4);
        ~Data() { *result = parts; }
    };
    for (int round = 0; round < 300; ++round) {
        std::vector<int> result;
        {
            auto data = make_shared_ptr<Data>(Data{&result});
            std::vector<Thread> threads;
            for (std::size_t t = 0; t < 4; ++t)
                threads.emplace_back([mine = data, t]() mutable {
                    mine->parts[t] = static_cast<int>(t) + 1;
                    mine.reset();
                });
            data.reset();
        }
        CHECK(result == (std::vector<int>{1, 2, 3, 4}));
    }
}

TEST(ConstructorsAndAlignment) {
    bool thrown = false;
    try {
        make_shared_ptr<Counted>(-1);
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    CHECK(thrown);
    for (int i = 0; i < 10; ++i) {
        const auto w = make_shared_ptr<Wide>();
        CHECK_EQ(reinterpret_cast<std::uintptr_t>(w.get()) % 128, 0u);
        CHECK_EQ(w->c, 'w');
    }
    struct Holder {
        explicit Holder(std::unique_ptr<int> v) : value(std::move(v)) {}
        std::unique_ptr<int> value;
    };
    CHECK_EQ(*make_shared_ptr<Holder>(std::make_unique<int>(3))->value, 3);
}

TEST(TheObjectGoesBeforeTheMemory) {
    WeakPtr<Counted> weak;
    {
        const auto p = make_shared_ptr<Counted>(1);
        weak = p;
        CHECK_EQ(alive.load(), 1);
    }
    CHECK_EQ(alive.load(), 0);
    CHECK(weak.expired());
}
