#pragma once
#include "Portfolio.h"
#include <iostream>
#include <fstream>
#include <chrono>
#include <ctime>
#include <string>

// ─────────────────────────────────────────────
//  Concrete Observer: ConsoleLogger
// ─────────────────────────────────────────────
class ConsoleLogger : public PortfolioObserver {
    std::string prefix_;
public:
    explicit ConsoleLogger(const std::string& prefix = "[LOG]")
        : prefix_(prefix) {}

    void onEvent(PortfolioEvent event, const std::string& detail) override {
        auto now = std::chrono::system_clock::now();
        std::time_t t = std::chrono::system_clock::to_time_t(now);
        char buf[20];
        std::strftime(buf, sizeof(buf), "%H:%M:%S", std::localtime(&t));
        std::string evStr;
        switch (event) {
            case PortfolioEvent::AssetAdded:         evStr = "ASSET_ADDED";    break;
            case PortfolioEvent::AssetRemoved:       evStr = "ASSET_REMOVED";  break;
            case PortfolioEvent::PriceUpdated:       evStr = "PRICE_UPDATED";  break;
            case PortfolioEvent::RebalanceTriggered: evStr = "REBALANCE";      break;
        }
        std::cout << prefix_ << " [" << buf << "] " << evStr << " | " << detail << "\n";
    }
};

// ─────────────────────────────────────────────
//  Concrete Observer: RiskAlertSystem
//  Fires warnings when portfolio risk exceeds threshold
// ─────────────────────────────────────────────
class RiskAlertSystem : public PortfolioObserver {
    Portfolio& portfolio_;
    double     riskThreshold_;

public:
    RiskAlertSystem(Portfolio& p, double threshold)
        : portfolio_(p), riskThreshold_(threshold) {}

    void onEvent(PortfolioEvent event, const std::string& /*detail*/) override {
        if (event == PortfolioEvent::PriceUpdated ||
            event == PortfolioEvent::AssetAdded   ||
            event == PortfolioEvent::RebalanceTriggered) {
            double risk = portfolio_.weightedRisk();
            if (risk > riskThreshold_) {
                std::cout << "\033[1;31m[ALERT] Portfolio weighted risk (" 
                          << std::fixed << std::setprecision(3) << risk
                          << ") exceeds threshold (" << riskThreshold_ << ")!\033[0m\n";
            }
        }
    }
};
