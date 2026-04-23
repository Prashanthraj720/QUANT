#pragma once
#include "Asset.h"
#include <cmath>

// ─────────────────────────────────────────────
//  Equity (Stock)
// ─────────────────────────────────────────────
class Equity : public Asset {
    double beta_;           // market sensitivity
    double annualDividend_; // dividend per share

public:
    Equity(const std::string& ticker, const std::string& name,
           double price, double qty, double beta = 1.0, double dividend = 0.0)
        : Asset(ticker, name, price, qty), beta_(beta), annualDividend_(dividend) {}

    std::string assetType()        const override { return "Equity"; }
    double      computeRisk()      const override { return beta_; }
    double      theoreticalValue() const override { return currentPrice_; }

    double beta()           const { return beta_; }
    double annualDividend() const { return annualDividend_; }
    double dividendYield()  const {
        return currentPrice_ > 0 ? (annualDividend_ / currentPrice_) * 100.0 : 0.0;
    }

    void print() const override;
};

// ─────────────────────────────────────────────
//  Fixed Income (Bond)  — uses PV of cash-flows
// ─────────────────────────────────────────────
class Bond : public Asset {
    double faceValue_;     // par value
    double couponRate_;    // annual coupon %
    int    maturityYears_; // years to maturity
    double yieldToMaturity_; // YTM (market rate)

public:
    Bond(const std::string& ticker, const std::string& name,
         double price, double qty,
         double faceValue, double couponRate,
         int maturityYears, double ytm)
        : Asset(ticker, name, price, qty),
          faceValue_(faceValue), couponRate_(couponRate),
          maturityYears_(maturityYears), yieldToMaturity_(ytm) {}

    std::string assetType() const override { return "Bond"; }

    // Risk proxy: modified duration
    double computeRisk() const override {
        double c   = faceValue_ * couponRate_;
        double pv  = theoreticalValue();
        if (pv == 0) return 0;
        double dur = 0.0;
        double y   = yieldToMaturity_;
        for (int t = 1; t <= maturityYears_; ++t)
            dur += t * (c / std::pow(1 + y, t));
        dur += maturityYears_ * (faceValue_ / std::pow(1 + y, maturityYears_));
        return (dur / pv) / (1 + y); // modified duration
    }

    // Theoretical price via DCF
    double theoreticalValue() const override {
        double c  = faceValue_ * couponRate_;
        double pv = 0.0;
        for (int t = 1; t <= maturityYears_; ++t)
            pv += c / std::pow(1 + yieldToMaturity_, t);
        pv += faceValue_ / std::pow(1 + yieldToMaturity_, maturityYears_);
        return pv;
    }

    double faceValue()      const { return faceValue_; }
    double couponRate()     const { return couponRate_; }
    int    maturityYears()  const { return maturityYears_; }
    double ytm()            const { return yieldToMaturity_; }

    void print() const override;
};

// ─────────────────────────────────────────────
//  Cryptocurrency
// ─────────────────────────────────────────────
class Crypto : public Asset {
    double volatility24h_; // 24-hr vol %
    double marketCap_;     // USD

public:
    Crypto(const std::string& ticker, const std::string& name,
           double price, double qty, double vol24h, double marketCap)
        : Asset(ticker, name, price, qty),
          volatility24h_(vol24h), marketCap_(marketCap) {}

    std::string assetType()        const override { return "Crypto"; }
    double      computeRisk()      const override { return volatility24h_; }
    double      theoreticalValue() const override { return currentPrice_; }

    double volatility24h() const { return volatility24h_; }
    double marketCap()     const { return marketCap_; }

    void print() const override;
};

// ─────────────────────────────────────────────
//  Commodity
// ─────────────────────────────────────────────
class Commodity : public Asset {
    std::string unit_;         // e.g. "barrel", "troy oz", "bushel"
    double      storageCost_;  // cost per unit per year
    double      convenienceYield_; // benefits of holding physical

public:
    Commodity(const std::string& ticker, const std::string& name,
              double price, double qty,
              const std::string& unit,
              double storageCost     = 0.0,
              double convenienceYield = 0.0)
        : Asset(ticker, name, price, qty),
          unit_(unit), storageCost_(storageCost),
          convenienceYield_(convenienceYield) {}

    std::string assetType() const override { return "Commodity"; }

    // Risk proxy: net carry cost
    double computeRisk() const override {
        return storageCost_ - convenienceYield_;
    }

    // Futures fair-value (1-year forward)
    double theoreticalValue() const override {
        return currentPrice_ * (1 + storageCost_ - convenienceYield_);
    }

    const std::string& unit()            const { return unit_; }
    double             storageCost()     const { return storageCost_; }
    double             convenienceYield() const { return convenienceYield_; }

    void print() const override;
};
