#pragma once
#include "AssetTypes.h"
#include <memory>
#include <string>
#include <stdexcept>

// ─────────────────────────────────────────────
//  Factory Pattern: AssetFactory
//  Centralises object creation with validation
// ─────────────────────────────────────────────
class AssetFactory {
public:
    // Prevent instantiation — pure static factory
    AssetFactory() = delete;

    static std::shared_ptr<Equity> createEquity(
        const std::string& ticker, const std::string& name,
        double price, double qty,
        double beta = 1.0, double dividend = 0.0)
    {
        validatePrice(price); validateQty(qty);
        return std::make_shared<Equity>(ticker, name, price, qty, beta, dividend);
    }

    static std::shared_ptr<Bond> createBond(
        const std::string& ticker, const std::string& name,
        double price, double qty,
        double faceValue, double couponRate,
        int maturityYears, double ytm)
    {
        validatePrice(price); validateQty(qty);
        if (couponRate < 0 || couponRate > 1)
            throw std::invalid_argument("Coupon rate must be between 0 and 1.");
        if (maturityYears <= 0)
            throw std::invalid_argument("Maturity must be positive.");
        return std::make_shared<Bond>(ticker, name, price, qty,
                                     faceValue, couponRate, maturityYears, ytm);
    }

    static std::shared_ptr<Crypto> createCrypto(
        const std::string& ticker, const std::string& name,
        double price, double qty,
        double vol24h, double marketCap)
    {
        validatePrice(price); validateQty(qty);
        if (vol24h < 0) throw std::invalid_argument("Volatility cannot be negative.");
        return std::make_shared<Crypto>(ticker, name, price, qty, vol24h, marketCap);
    }

    static std::shared_ptr<Commodity> createCommodity(
        const std::string& ticker, const std::string& name,
        double price, double qty,
        const std::string& unit,
        double storageCost = 0.0, double convYield = 0.0)
    {
        validatePrice(price); validateQty(qty);
        return std::make_shared<Commodity>(ticker, name, price, qty,
                                           unit, storageCost, convYield);
    }

private:
    static void validatePrice(double p) {
        if (p <= 0) throw std::invalid_argument("Price must be positive.");
    }
    static void validateQty(double q) {
        if (q <= 0) throw std::invalid_argument("Quantity must be positive.");
    }
};
