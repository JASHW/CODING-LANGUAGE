#include "order_book.hpp"
#include "strategy.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <vector>

namespace {

const char* to_string(hft::Signal signal) {
    switch (signal) {
    case hft::Signal::Buy: return "BUY";
    case hft::Signal::Sell: return "SELL";
    case hft::Signal::Flat: return "FLAT";
    }
    return "UNKNOWN";
}

long long percentile_ns(std::vector<long long> samples, double percentile) {
    if (samples.empty()) return 0;
    std::sort(samples.begin(), samples.end());
    const auto rank = static_cast<std::size_t>(
        percentile * static_cast<double>(samples.size() - 1) + 0.5);
    return samples[rank];
}

} // namespace

int main() {
    using Clock = std::chrono::steady_clock;
    using namespace hft;

    // Prices are integer ticks. For example, 10'000 could represent $100.00
    // when one tick is one cent.
    constexpr std::array<MarketEvent, 12> replay{{
        {Side::Bid, 10'000, 8}, {Side::Ask, 10'002, 6},
        {Side::Bid,  9'999, 5}, {Side::Ask, 10'003, 9},
        {Side::Bid, 10'000, 14}, {Side::Ask, 10'002, 5},
        {Side::Ask, 10'001, 12}, {Side::Bid, 10'000, 10},
        {Side::Ask, 10'001, 3}, {Side::Bid, 10'000, 2},
        {Side::Ask, 10'001, 8}, {Side::Bid, 10'000, 12},
    }};

    OrderBook book;
    ImbalanceStrategy strategy{0.35};
    std::vector<long long> event_latency_ns;
    event_latency_ns.reserve(replay.size());

    std::cout << "event  bid(px x qty)  ask(px x qty)  imbalance  signal\n";
    std::size_t event_number = 0;

    for (const MarketEvent& event : replay) {
        const auto start = Clock::now();
        book.apply(event);
        const auto snapshot = book.top();

        if (snapshot) {
            const Signal signal = strategy.evaluate(*snapshot);
            const auto finish = Clock::now();
            event_latency_ns.push_back(
                std::chrono::duration_cast<std::chrono::nanoseconds>(finish - start).count());

            std::cout << std::setw(5) << ++event_number << "  "
                      << snapshot->best_bid.price << " x " << snapshot->best_bid.quantity << "       "
                      << snapshot->best_ask.price << " x " << snapshot->best_ask.quantity << "       "
                      << std::fixed << std::setprecision(2) << snapshot->imbalance() << "      "
                      << to_string(signal) << '\n';
        } else {
            const auto finish = Clock::now();
            event_latency_ns.push_back(
                std::chrono::duration_cast<std::chrono::nanoseconds>(finish - start).count());
        }
    }

    const long long p50 = percentile_ns(event_latency_ns, 0.50);
    const long long p99 = percentile_ns(event_latency_ns, 0.99);
    std::cout << "\nReplay events: " << event_latency_ns.size() << '\n'
              << "Processing latency (illustrative only): p50=" << p50
              << " ns, p99=" << p99 << " ns\n";
}
