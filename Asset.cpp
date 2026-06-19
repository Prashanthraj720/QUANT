#include "../include/Asset.h"
#include "../include/AssetTypes.h"
#include <iostream>
#include <iomanip>

// ── Colour helpers ────────────────────────────
#define BOLD   "\033[1m"
#define CYAN   "\033[36m"
#define GREEN  "\033[32m"
#define YELLOW "\033[33m"
#define MAGENTA "\033[35m"
#define RESET  "\033[0m"

void Asset::print() const {
    std::cout << std::fixed << std::setprecision(2);
    std::cout << BOLD << "  [" << assetType() << "] " << ticker_ 
              << " — " << name_ << RESET << "\n"
              << "    Price    : $" << currentPrice_ << "\n"
              << "    Qty      : "  << quantity_     << "\n"
              << "    MktValue : $" << marketValue() << "\n";
}

void Equity::print() const {
    std::cout << std::fixed << std::setprecision(2);
    std::cout << GREEN << BOLD << "  [Equity] " << ticker_ 
              << " — " << name_ << RESET << "\n"
              << "    Price         : $" << currentPrice_       << "\n"
              << "    Quantity      : "  << quantity_           << " shares\n"
              << "    Market Value  : $" << marketValue()       << "\n"
              << "    Beta          : "  << beta_               << "\n"
              << "    Dividend Yield: "  << dividendYield()     << "%\n";
}

void Bond::print() const {
    std::cout << std::fixed << std::setprecision(4);
    std::cout << CYAN << BOLD << "  [Bond] " << ticker_ 
              << " — " << name_ << RESET << "\n"
              << "    Face Value      : $" << faceValue_                        << "\n"
              << "    Coupon Rate     : "  << couponRate_ * 100 << "%\n"
              << "    Maturity        : "  << maturityYears_    << " years\n"
              << "    YTM             : "  << yieldToMaturity_ * 100 << "%\n"
              << "    Theoretical PV  : $" << std::setprecision(2) 
                                            << theoreticalValue() << "\n"
              << "    Market Value    : $" << marketValue()        << "\n"
              << "    Mod. Duration   : "  << std::setprecision(4) 
                                            << computeRisk()       << " years\n";
}

void Crypto::print() const {
    std::cout << std::fixed << std::setprecision(2);
    std::cout << YELLOW << BOLD << "  [Crypto] " << ticker_ 
              << " — " << name_ << RESET << "\n"
              << "    Price       : $" << currentPrice_      << "\n"
              << "    Quantity    : "  << quantity_          << "\n"
              << "    Market Value: $" << marketValue()      << "\n"
              << "    24h Vol     : "  << volatility24h_     << "%\n"
              << "    Market Cap  : $" << marketCap_ / 1e9   << "B\n";
}

void Commodity::print() const {
    std::cout << std::fixed << std::setprecision(2);
    std::cout << MAGENTA << BOLD << "  [Commodity] " << ticker_ 
              << " — " << name_ << RESET << "\n"
              << "    Spot Price     : $" << currentPrice_         << " / " << unit_ << "\n"
              << "    Quantity       : "  << quantity_             << " " << unit_ << "s\n"
              << "    Market Value   : $" << marketValue()         << "\n"
              << "    Forward Value  : $" << theoreticalValue()    << "\n"
              << "    Storage Cost   : "  << storageCost_ * 100    << "%\n"
              << "    Conv. Yield    : "  << convenienceYield_ * 100 << "%\n";
}
