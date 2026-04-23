#include "../include/AssetFactory.h"
#include "../include/Portfolio.h"
#include "../include/RiskEngine.h"
#include "../include/Observers.h"
#include <iostream>
#include <vector>
#include <iomanip>
#include <sstream>
#include <fstream> // Database File I/O
#include <future>  // <-- C++ Multithreading

// Networking & JSON Libraries
#include "../include/httplib.h"
#include "../include/json.hpp"
using json = nlohmann::json;

#define BOLD   "\033[1m"
#define GREEN  "\033[32m"
#define RED    "\033[31m"
#define CYAN   "\033[36m"
#define RESET  "\033[0m"
#define SECTION(x) std::cout << BOLD << CYAN << "\n══════════════════════════════════════\n  " << x << "\n══════════════════════════════════════\n" << RESET

// ─────────────────────────────────────────────────
//  Live Market Data Fetcher (Talks to Python Microservice)
// ─────────────────────────────────────────────────
double fetchLivePrice(const std::string& symbol, bool isINR = false) {
    httplib::Client cli("http://localhost:5000");
    std::string endpoint = "/quote?symbol=" + symbol;
    auto res = cli.Get(endpoint.c_str());

    if (res && res->status == 200) {
        try {
            json responseData = json::parse(res->body);
            double price = responseData["price"];
            if (isINR) return price / 83.5; 
            return price;
        } catch (...) {}
    }
    std::cerr << RED << "  [ERROR] C++ failed to get price for " << symbol << RESET << "\n";
    return -1.0; 
}

int main() {
    std::cout << BOLD << GREEN <<
        R"(
  ╔══════════════════════════════════════════════════╗
  ║  Multi-Asset Quantitative Portfolio Manager      ║
  ║  C++ OOP Demo — Advanced Design Patterns         ║
  ╚══════════════════════════════════════════════════╝
)" << RESET;

    SECTION("1. Creating Portfolio & Subscribing Observers");
    Portfolio portfolio("Quant Alpha Fund", 50000.0); // Start with $50k Cash
    ConsoleLogger   logger("[EVENT]");
    RiskAlertSystem alertSystem(portfolio, 1.5); 
    portfolio.subscribe(&logger);
    portfolio.subscribe(&alertSystem);

    // ─────────────────────────────────────────────────
    //  2. THE BOOTLOADER: Restore State from Database
    // ─────────────────────────────────────────────────
    SECTION("2. Booting Database & Restoring State");
    std::ifstream dbFile("portfolio_db.json");
    
    if (dbFile.is_open()) {
        std::cout << GREEN << "  [DATABASE] Found portfolio_db.json! Restoring saved trades..." << RESET << "\n";
        std::string line;
        
        while (std::getline(dbFile, line)) {
            if (line.empty()) continue; // Skip blank lines
            
            try {
                // Parse the saved JSON trade receipt
                json order = json::parse(line);
                std::string ticker = order["ticker"];
                std::string name   = order["name"];
                std::string type   = order["type"];
                double price       = order["price"];
                double qty         = order["qty"];
                double beta        = order["beta"];

                std::cout << "  [RESTORE] Restoring " << qty << " shares of " << ticker << "\n";

                // Rebuild the asset dynamically
                if (type == "Crypto") {
                    portfolio.addAsset(AssetFactory::createCrypto(ticker, name, price, qty, beta, 1e9));
                } else if (type == "Bond") {
                    portfolio.addAsset(AssetFactory::createBond(ticker, name, price, qty, 1000.0, 0.05, 10, 0.05));
                } else if (type == "Commodity") {
                    portfolio.addAsset(AssetFactory::createCommodity(ticker, name, price, qty, "unit", 0.01, 0.02));
                } else {
                    portfolio.addAsset(AssetFactory::createEquity(ticker, name, price, qty, beta, 0.0));
                }

            } catch (const std::exception& e) {
                std::cerr << RED << "  [ERROR] Corrupted line in database: " << e.what() << RESET << "\n";
            }
        }
        dbFile.close();
        std::cout << GREEN << "  [DATABASE] Restore Complete." << RESET << "\n";
        
    } else {
        std::cout << CYAN << "  [DATABASE] No database found. Starting with a blank slate." << RESET << "\n";
        // Give the user one default asset so the system isn't completely empty
        portfolio.addAsset(AssetFactory::createEquity("SPY", "S&P 500 ETF", 510.00, 10, 1.0, 0.0));
    }

    SECTION("3. Current Holdings");
    portfolio.printHoldings();

    SECTION("4. Portfolio Summary & Allocation");
    portfolio.printSummary();

    SECTION("11. C++ REST API Server");
    std::cout << BOLD << "  Starting C++ backend server..." << RESET << "\n";

    httplib::Server svr;
    svr.set_mount_point("/", "./web");

    // --- AUTO-FILL ENDPOINT ---
    svr.Get("/api/quote", [&](const httplib::Request& req, httplib::Response& res) {
        if (req.has_param("symbol")) {
            std::string ticker = req.get_param_value("symbol");
            std::string fetchTicker = ticker;
            if (ticker == "BTC" || ticker == "ETH" || ticker == "DOGE") fetchTicker += "-USD";
            double price = fetchLivePrice(fetchTicker, false); 
            
            std::stringstream jsonOut;
            jsonOut << "{ \"price\": " << price << " }";
            res.set_content(jsonOut.str(), "application/json");
        }
    });

    // --- POST ENDPOINT TO RECEIVE TRADES & SAVE TO DB ---
    svr.Post("/api/trade", [&](const httplib::Request& req, httplib::Response& res) {
        try {
            json order = json::parse(req.body);
            std::string ticker = order["ticker"];
            std::string name   = order["name"];
            std::string type   = order["type"];
            double price       = order["price"];
            double qty         = order["qty"];
            double beta        = order["beta"];

            std::cout << CYAN << "  [API] Received Trade Order: BUY " << qty << "x " << ticker << RESET << "\n";

            if (type == "Crypto") portfolio.addAsset(AssetFactory::createCrypto(ticker, name, price, qty, beta, 1e9));
            else if (type == "Bond") portfolio.addAsset(AssetFactory::createBond(ticker, name, price, qty, 1000.0, 0.05, 10, 0.05));
            else if (type == "Commodity") portfolio.addAsset(AssetFactory::createCommodity(ticker, name, price, qty, "unit", 0.01, 0.02));
            else portfolio.addAsset(AssetFactory::createEquity(ticker, name, price, qty, beta, 0.0));

            // Append to database
            std::ofstream dbOut("portfolio_db.json", std::ios::app);
            if (dbOut.is_open()) {
                dbOut << order.dump() << "\n";
                dbOut.close();
                std::cout << GREEN << "  [DATABASE] Trade permanently saved to portfolio_db.json" << RESET << "\n";
            }

            res.set_content("{\"status\": \"Trade executed successfully\"}", "application/json");
            res.set_header("Access-Control-Allow-Origin", "*");

        } catch (const std::exception& e) {
            std::cerr << RED << "  [ERROR] Failed to process trade: " << e.what() << RESET << "\n";
            res.status = 400;
            res.set_content("{\"status\": \"error\"}", "application/json");
        }
    });

 // --- UPGRADED: POST ENDPOINT WITH CASH VALIDATION ---
    svr.Post("/api/trade", [&](const httplib::Request& req, httplib::Response& res) {
        try {
            json order = json::parse(req.body);
            std::string ticker = order["ticker"];
            std::string name   = order["name"];
            std::string type   = order["type"];
            double price       = order["price"];
            double qty         = order["qty"];
            double beta        = order["beta"];

            // 1. Calculate the actual financial impact
            double totalCost = price * qty;
            std::cout << CYAN << "  [TRADE] Attempting to buy " << qty << "x " << ticker << " at $" << price << RESET << "\n";

            // 2. THE GATEKEEPER: Check if you have enough cash
            if (portfolio.cashBalance() < totalCost) {
                std::cout << RED << "  [REJECTED] Insufficient Funds! Balance: $" << portfolio.cashBalance() 
                          << " | Required: $" << totalCost << RESET << "\n";
                
                res.status = 400; // Client Error
                res.set_content("{\"status\": \"Insufficient Funds! You only have $" + std::to_string((int)portfolio.cashBalance()) + "\"}", "application/json");
                return; // Stop here! Don't add the asset.
            }

            // 3. SUCCESS: Deduct the cash and add the asset
            portfolio.adjustCash(-totalCost); // Deduct money
            
            if (type == "Crypto") portfolio.addAsset(AssetFactory::createCrypto(ticker, name, price, qty, beta, 1e9));
            else if (type == "Bond") portfolio.addAsset(AssetFactory::createBond(ticker, name, price, qty, 1000.0, 0.05, 10, 0.05));
            else if (type == "Commodity") portfolio.addAsset(AssetFactory::createCommodity(ticker, name, price, qty, "unit", 0.01, 0.02));
            else portfolio.addAsset(AssetFactory::createEquity(ticker, name, price, qty, beta, 0.0));

            // 4. PERSISTENCE: Save to Database
            std::ofstream dbOut("portfolio_db.json", std::ios::app);
            if (dbOut.is_open()) {
                dbOut << order.dump() << "\n";
                dbOut.close();
            }

            res.set_content("{\"status\": \"Trade successful!\"}", "application/json");
            std::cout << GREEN << "  [SUCCESS] Trade executed. New Cash Balance: $" << portfolio.cashBalance() << RESET << "\n";

        } catch (const std::exception& e) {
            res.status = 400;
            res.set_content("{\"status\": \"Error processing order\"}", "application/json");
        }
    });

    // --- MAIN PORTFOLIO ENDPOINT (MULTITHREADED) ---
    svr.Get("/api/portfolio", [&](const httplib::Request& req, httplib::Response& res) {
        std::cout << CYAN << "  [API] Fetching live market data concurrently..." << RESET << "\n";
        
        // 1. Create a list to hold our parallel background threads
        std::vector<std::future<std::pair<std::string, double>>> futures;

        // 2. Launch a thread for EVERY asset in your portfolio simultaneously
        for (const auto& a : portfolio.assets()) {
            std::string ticker = a->ticker();
            
            futures.push_back(std::async(std::launch::async, [ticker]() {
                std::string fetchTicker = ticker;
                // Yahoo uses -USD for crypto
                if (ticker == "BTC" || ticker == "ETH" || ticker == "DOGE") fetchTicker += "-USD";
                bool isINR = (ticker.find(".NS") != std::string::npos); // Check if Indian Stock
                
                return std::make_pair(ticker, fetchLivePrice(fetchTicker, isINR));
            }));
        }

        // 3. Wait for all threads to finish
        for (auto& f : futures) {
            auto result = f.get();
            if (result.second > 0) {
                auto asset = portfolio.findAsset(result.first);
                if (asset) asset->updatePrice(result.second);
            }
        }

        // 4. Build the JSON Response
        std::stringstream jsonOut;
        jsonOut << std::fixed << std::setprecision(2);
        jsonOut << "{\n  \"totalValue\": " << portfolio.totalValue() << ",\n"
                << "  \"cashBalance\": " << portfolio.cashBalance() << ",\n"
                << "  \"weightedRisk\": " << portfolio.weightedRisk() << ",\n"
                << "  \"assets\": [\n";
        
        const auto& assets = portfolio.assets();
        for (size_t i = 0; i < assets.size(); ++i) {
            const auto& a = assets[i];
            jsonOut << "    { \"ticker\": \"" << a->ticker()
                    << "\", \"type\": \""     << a->assetType()
                    << "\", \"value\": "      << a->marketValue()
                    << ", \"risk\": "         << a->computeRisk()
                    << ", \"price\": "        << a->currentPrice() << " }";
            if (i < assets.size() - 1) jsonOut << ",";
            jsonOut << "\n";
        }
        jsonOut << "  ]\n}";

        res.set_content(jsonOut.str(), "application/json");
        std::cout << GREEN << "  [API] Served parallel data instantly." << RESET << "\n";
    });

    std::cout << CYAN << "  Server is listening at http://localhost:8080\n" << RESET;
    std::cout << "  Press Ctrl+C to shut down the engine.\n\n";
    svr.listen("0.0.0.0", 8080);

    return 0;
}