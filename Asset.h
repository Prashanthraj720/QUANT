#pragma once
#include <string>
#include <memory>
#include <stdexcept>

// ─────────────────────────────────────────────
//  Abstract Base: Asset  (Template Method Pattern)
// ─────────────────────────────────────────────
class Asset {
protected:
    std::string ticker_;
    std::string name_;
    double currentPrice_;
    double quantity_;

public:
    Asset(const std::string& ticker, const std::string& name,
          double price, double qty)
        : ticker_(ticker), name_(name), currentPrice_(price), quantity_(qty) {
        if (price < 0 || qty < 0)
            throw std::invalid_argument("Price and quantity must be non-negative.");
    }

    virtual ~Asset() = default;

    virtual std::string assetType()          const = 0;
    virtual double      computeRisk()        const = 0;
    virtual double      theoreticalValue()   const = 0;

    virtual double marketValue() const {
        return theoreticalValue() * quantity_;
    }

    const std::string& ticker()       const { return ticker_; }
    const std::string& name()         const { return name_; }
    double             currentPrice() const { return currentPrice_; }
    double             quantity()     const { return quantity_; }

    void updatePrice(double p) {
        if (p < 0) throw std::invalid_argument("Price cannot be negative.");
        currentPrice_ = p;
    }
    void updateQuantity(double q) {
        if (q < 0) throw std::invalid_argument("Quantity cannot be negative.");
        quantity_ = q;
    }

    virtual void print() const;
};