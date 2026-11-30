#pragma once

#include "order_book.hpp"

namespace hft {

enum class Signal { Buy, Sell, Flat };

class ImbalanceStrategy {
public:
    explicit ImbalanceStrategy(double threshold) : threshold_{threshold} {
        if (threshold_ <= 0.0 || threshold_ > 1.0) {
            throw std::invalid_argument("threshold must be in (0, 1]");
        }
    }

    Signal evaluate(const BookSnapshot& book) const {
        const double imbalance = book.imbalance();
        if (imbalance >= threshold_) return Signal::Buy;
        if (imbalance <= -threshold_) return Signal::Sell;
        return Signal::Flat;
    }

private:
    double threshold_;
};

} // namespace hft
