#pragma once
#include <vector>
#include <numeric>
#include <cmath>
#include <algorithm>
#include <stdexcept>

// ─────────────────────────────────────────────
//  Template: RiskEngine  (Strategy Pattern via templates)
//  Works on any container of doubles (returns, prices, etc.)
// ─────────────────────────────────────────────
template <typename Container = std::vector<double>>
class RiskEngine {
public:
    // ── Mean ──────────────────────────────────
    static double mean(const Container& data) {
        if (data.empty()) throw std::runtime_error("Empty data set.");
        return std::accumulate(data.begin(), data.end(), 0.0) / data.size();
    }

    // ── Variance (sample) ────────────────────
    static double variance(const Container& data) {
        if (data.size() < 2) throw std::runtime_error("Need at least 2 data points.");
        double m = mean(data);
        double sq_sum = 0.0;
        for (const auto& v : data) sq_sum += (v - m) * (v - m);
        return sq_sum / (data.size() - 1);
    }

    // ── Std Deviation ────────────────────────
    static double stddev(const Container& data) {
        return std::sqrt(variance(data));
    }

    // ── Annualised Volatility (from daily returns) ─
    static double annualisedVol(const Container& dailyReturns) {
        return stddev(dailyReturns) * std::sqrt(252.0);
    }

    // ── Sharpe Ratio ────────────────────────
    static double sharpe(const Container& dailyReturns, double riskFreeDaily = 0.0) {
        double excessMean = mean(dailyReturns) - riskFreeDaily;
        double vol        = stddev(dailyReturns);
        if (vol == 0) throw std::runtime_error("Zero volatility — Sharpe undefined.");
        return (excessMean / vol) * std::sqrt(252.0);
    }

    // ── Maximum Drawdown ────────────────────
    static double maxDrawdown(const Container& prices) {
        if (prices.size() < 2) return 0.0;
        double peak = *prices.begin();
        double maxDD = 0.0;
        for (const auto& p : prices) {
            if (p > peak) peak = p;
            double dd = (peak - p) / peak;
            if (dd > maxDD) maxDD = dd;
        }
        return maxDD * 100.0; // as %
    }

    // ── Value at Risk (Historical, 95%) ─────
    static double historicalVaR(Container returns, double confidenceLevel = 0.95) {
        if (returns.empty()) throw std::runtime_error("Empty returns.");
        std::sort(returns.begin(), returns.end());
        size_t idx = static_cast<size_t>((1.0 - confidenceLevel) * returns.size());
        return -returns[idx]; // positive number = potential loss
    }

    // ── Sortino Ratio ────────────────────────
    static double sortino(const Container& dailyReturns, double targetReturn = 0.0) {
        double m = mean(dailyReturns);
        double downside = 0.0;
        int    count    = 0;
        for (const auto& r : dailyReturns) {
            if (r < targetReturn) {
                downside += (r - targetReturn) * (r - targetReturn);
                ++count;
            }
        }
        if (count == 0) return std::numeric_limits<double>::infinity();
        double downsideStd = std::sqrt(downside / count) * std::sqrt(252.0);
        return ((m - targetReturn) * 252.0) / downsideStd;
    }

    // ── Beta (asset vs benchmark) ────────────
    static double beta(const Container& assetReturns,
                       const Container& benchmarkReturns) {
        if (assetReturns.size() != benchmarkReturns.size())
            throw std::invalid_argument("Return series must be same length.");
        double covSum = 0.0;
        double varSum = 0.0;
        double aM = mean(assetReturns);
        double bM = mean(benchmarkReturns);
        for (size_t i = 0; i < assetReturns.size(); ++i) {
            covSum += (assetReturns[i] - aM) * (benchmarkReturns[i] - bM);
            varSum += (benchmarkReturns[i] - bM) * (benchmarkReturns[i] - bM);
        }
        if (varSum == 0) throw std::runtime_error("Zero benchmark variance.");
        return covSum / varSum;
    }
};

// ─────────────────────────────────────────────
//  Convenience alias
// ─────────────────────────────────────────────
using Quant = RiskEngine<std::vector<double>>;
