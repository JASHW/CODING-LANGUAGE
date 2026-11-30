#pragma once

#include <functional>
#include <map>
#include <optional>
#include <stdexcept>

namespace hft {

using Price = long long;    // Integer ticks; avoid floating-point prices.
using Quantity = long long;

enum class Side { Bid, Ask };

struct MarketEvent {
    Side side;
    Price price;
    Quantity quantity; // A quantity of zero removes the whole price level.
};

struct Level {
    Price price;
    Quantity quantity;
};

struct BookSnapshot {
    Level best_bid;
    Level best_ask;

    double midpoint() const {
        return (static_cast<double>(best_bid.price) +
                static_cast<double>(best_ask.price)) / 2.0;
    }

    double imbalance() const {
        const double total = static_cast<double>(best_bid.quantity) +
                             static_cast<double>(best_ask.quantity);
        if (total == 0.0) return 0.0;
        return (static_cast<double>(best_bid.quantity) -
                static_cast<double>(best_ask.quantity)) / total;
    }
};

class OrderBook {
public:
    void apply(const MarketEvent& event) {
        if (event.price <= 0 || event.quantity < 0) {
            throw std::invalid_argument("price must be positive and quantity non-negative");
        }

        if (event.side == Side::Bid) {
            update_level(bids_, event.price, event.quantity);
        } else {
            update_level(asks_, event.price, event.quantity);
        }
    }

    std::optional<BookSnapshot> top() const {
        if (bids_.empty() || asks_.empty()) return std::nullopt;

        const auto bid = bids_.begin();
        const auto ask = asks_.begin();
        if (bid->first >= ask->first) {
            throw std::logic_error("order book is crossed or locked");
        }

        return BookSnapshot{
            Level{bid->first, bid->second},
            Level{ask->first, ask->second},
        };
    }

private:
    using Bids = std::map<Price, Quantity, std::greater<Price>>;
    using Asks = std::map<Price, Quantity>;

    template <typename Levels>
    static void update_level(Levels& levels, Price price, Quantity quantity) {
        if (quantity == 0) {
            levels.erase(price);
        } else {
            levels[price] = quantity;
        }
    }

    Bids bids_;
    Asks asks_;
};

} // namespace hft
