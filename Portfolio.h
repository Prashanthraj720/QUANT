#pragma once
#include "Asset.h"
#include "RiskEngine.h"
#include <vector>
#include <memory>
#include <string>
#include <unordered_map>
#include <functional>
#include <iostream>
#include <iomanip>
#include <algorithm>

// ─────────────────────────────────────────────
//  Observer Pattern: Portfolio event callbacks
// ─────────────────────────────────────────────
enum class PortfolioEvent { AssetAdded, AssetRemoved, PriceUpdated, RebalanceTriggered };

using EventCallback = std::function<void(PortfolioEvent, const std::string&)>;

class PortfolioObserver {
public:
    virtual ~PortfolioObserver() = default;
    virtual void onEvent(PortfolioEvent event, const std::string& detail) = 0;
};

// ─────────────────────────────────────────────
//  Portfolio (Subject in Observer pattern)
// ─────────────────────────────────────────────
class Portfolio {
    std::string name_;
    std::vector<std::shared_ptr<Asset>> assets_;
    std::vector<PortfolioObserver*>     observers_;
    double                              cashBalance_;

    void notify(PortfolioEvent e, const std::string& detail) {
        for (auto* obs : observers_) obs->onEvent(e, detail);
    }

public:
    explicit Portfolio(const std::string& name, double initialCash = 0.0)
        : name_(name), cashBalance_(initialCash) {}

    void subscribe(PortfolioObserver* obs)   { observers_.push_back(obs); }
    void unsubscribe(PortfolioObserver* obs) {
        observers_.erase(std::remove(observers_.begin(), observers_.end(), obs),
                         observers_.end());
    }

    void addAsset(std::shared_ptr<Asset> asset) {
        assets_.push_back(asset);
        notify(PortfolioEvent::AssetAdded, asset->ticker() + " (" + asset->assetType() + ")");
    }

    bool removeAsset(const std::string& ticker) {
        auto it = std::find_if(assets_.begin(), assets_.end(),
            [&](const auto& a) { return a->ticker() == ticker; });
        if (it == assets_.end()) return false;
        notify(PortfolioEvent::AssetRemoved, ticker);
        assets_.erase(it);
        return true;
    }

    std::shared_ptr<Asset> findAsset(const std::string& ticker) const {
        auto it = std::find_if(assets_.begin(), assets_.end(),
            [&](const auto& a) { return a->ticker() == ticker; });
        return (it != assets_.end()) ? *it : nullptr;
    }

    bool updatePrice(const std::string& ticker, double newPrice) {
        auto asset = findAsset(ticker);
        if (!asset) return false;
        asset->updatePrice(newPrice);
        notify(PortfolioEvent::PriceUpdated,
               ticker + " -> $" + std::to_string(newPrice));
        return true;
    }

    double totalValue() const {
        double total = cashBalance_;
        for (const auto& a : assets_) total += a->marketValue();
        return total;
    }

    double cashBalance() const { return cashBalance_; }
    void   setCash(double c)   { cashBalance_ = c; }
    void   adjustCash(double amount) { cashBalance_ += amount; }

    std::unordered_map<std::string, double> weights() const {
        double tv = totalValue();
        std::unordered_map<std::string, double> w;
        if (tv == 0) return w;
        for (const auto& a : assets_)
            w[a->ticker()] = a->marketValue() / tv;
        return w;
    }

    std::unordered_map<std::string, double> allocationByType() const {
        double tv = totalValue();
        std::unordered_map<std::string, double> alloc;
        if (tv == 0) return alloc;
        for (const auto& a : assets_)
            alloc[a->assetType()] += a->marketValue() / tv * 100.0;
        return alloc;
    }

    double weightedRisk() const {
        double tv = totalValue();
        if (tv == 0) return 0;
        double risk = 0;
        for (const auto& a : assets_)
            risk += (a->marketValue() / tv) * a->computeRisk();
        return risk;
    }

    void rebalance(const std::unordered_map<std::string, double>& targetWeights) {
        double tv = totalValue();
        for (const auto& [ticker, targetW] : targetWeights) {
            auto asset = findAsset(ticker);
            if (!asset) continue;
            double targetValue = tv * targetW;
            double newQty      = targetValue / asset->currentPrice();
            asset->updateQuantity(newQty);
        }
        notify(PortfolioEvent::RebalanceTriggered, "Portfolio rebalanced.");
    }

    void printSummary() const;
    void printHoldings() const;

    const std::string&                         name()   const { return name_; }
    const std::vector<std::shared_ptr<Asset>>& assets() const { return assets_; }
};