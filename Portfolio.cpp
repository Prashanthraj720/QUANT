#include "../include/Portfolio.h"
#include <iostream>
#include <iomanip>

#define BOLD   "\033[1m"
#define BLUE   "\033[34m"
#define WHITE  "\033[37m"
#define RESET  "\033[0m"
#define LINE   "─────────────────────────────────────────────────────────\n"

void Portfolio::printHoldings() const {
    std::cout << BOLD << BLUE << "\n" << LINE
              << "  Portfolio: " << name_ << "\n" << LINE << RESET;
    if (assets_.empty()) {
        std::cout << "  (No holdings)\n";
    } else {
        for (const auto& a : assets_) {
            a->print();
            std::cout << "\n";
        }
    }
    std::cout << BOLD << "  Cash Balance : $" << std::fixed 
              << std::setprecision(2) << cashBalance_ << RESET << "\n";
    std::cout << BLUE << LINE << RESET;
}

void Portfolio::printSummary() const {
    auto alloc = allocationByType();
    auto w     = weights();
    double tv  = totalValue();

    std::cout << BOLD << BLUE << "\n" << LINE
              << "  PORTFOLIO SUMMARY — " << name_ << "\n" << LINE << RESET;

    std::cout << std::fixed << std::setprecision(2);
    std::cout << BOLD << "  Total Value     : $" << tv          << "\n"
              << "  Cash Balance    : $" << cashBalance_        << "\n"
              << "  # of Assets     : "  << assets_.size()      << "\n"
              << "  Weighted Risk   : "  << std::setprecision(4) 
                                          << weightedRisk()     << "\n" << RESET;

    std::cout << "\n  " << BOLD << "Asset Type Allocation:\n" << RESET;
    for (const auto& [type, pct] : alloc)
        std::cout << "    " << std::setw(12) << std::left << type
                  << ": " << std::setprecision(2) << pct << "%\n";

    std::cout << "\n  " << BOLD << "Individual Weights:\n" << RESET;
    for (const auto& [ticker, wt] : w)
        std::cout << "    " << std::setw(8) << std::left << ticker
                  << ": " << wt * 100.0 << "%\n";

    std::cout << BLUE << LINE << RESET;
}