#include <iostream>
#include <vector>
#include <fstream>
#include <sstream>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <string>
#include <numeric>
#include <algorithm>

// ─────────────────────────────────────────────
//  Configuration
// ─────────────────────────────────────────────
static const int    DATA_POINTS      = 10000;
static const int    MA_PERIOD        = 20;
static const double ANOMALY_SIGMA    = 2.2;    // threshold: ~7.7% anomaly rate
static const double SPIKE_PROB       = 0.01;   // 1 % probability
static const double SPIKE_LOW        = 15.0;
static const double SPIKE_HIGH       = 30.0;
static const double BASE_PRICE       = 100.0;
static const double VOLATILITY       = 1.2;    // random-walk step std-dev
static const unsigned int SEED       = 234;    // reproducible results
static const std::string OUTPUT_FILE = "anomaly_report.csv";

// ─────────────────────────────────────────────
//  Lightweight Box-Muller normal sample
// ─────────────────────────────────────────────
static bool   bm_ready = false;
static double bm_spare = 0.0;

double randn() {
    if (bm_ready) { bm_ready = false; return bm_spare; }
    double u, v, s;
    do {
        u = (double)rand() / RAND_MAX * 2.0 - 1.0;
        v = (double)rand() / RAND_MAX * 2.0 - 1.0;
        s = u * u + v * v;
    } while (s >= 1.0 || s == 0.0);
    double mul = std::sqrt(-2.0 * std::log(s) / s);
    bm_spare = v * mul;
    bm_ready = true;
    return u * mul;
}

// ─────────────────────────────────────────────
//  Price generator: random walk + spike events
// ─────────────────────────────────────────────
std::vector<double> generatePriceStream() {
    std::vector<double> prices;
    prices.reserve(DATA_POINTS);
    double price = BASE_PRICE;
    for (int i = 0; i < DATA_POINTS; ++i) {
        double step = VOLATILITY * randn();
        // 1 % spike injection
        if ((double)rand() / RAND_MAX < SPIKE_PROB) {
            double magnitude = SPIKE_LOW + (double)rand() / RAND_MAX * (SPIKE_HIGH - SPIKE_LOW);
            step += ((rand() % 2 == 0) ? 1.0 : -1.0) * magnitude;
        }
        price += step;
        prices.push_back(price);
    }
    return prices;
}

// ─────────────────────────────────────────────
//  20-period rolling moving average (STL vector)
// ─────────────────────────────────────────────
std::vector<double> computeMovingAverage(const std::vector<double>& prices) {
    std::vector<double> ma(prices.size(), 0.0);
    for (int i = MA_PERIOD - 1; i < (int)prices.size(); ++i) {
        double sum = 0.0;
        for (int j = i - MA_PERIOD + 1; j <= i; ++j) sum += prices[j];
        ma[i] = sum / MA_PERIOD;
    }
    return ma;
}

// ─────────────────────────────────────────────
//  Rolling standard deviation over MA window
// ─────────────────────────────────────────────
std::vector<double> computeRollingStdDev(const std::vector<double>& prices) {
    std::vector<double> stddev(prices.size(), 0.0);
    for (int i = MA_PERIOD - 1; i < (int)prices.size(); ++i) {
        double sum = 0.0, sumSq = 0.0;
        for (int j = i - MA_PERIOD + 1; j <= i; ++j) {
            sum   += prices[j];
            sumSq += prices[j] * prices[j];
        }
        double mean = sum / MA_PERIOD;
        double var  = sumSq / MA_PERIOD - mean * mean;
        stddev[i]   = std::sqrt(std::max(var, 0.0));
    }
    return stddev;
}

// ─────────────────────────────────────────────
//  Anomaly record
// ─────────────────────────────────────────────
struct Anomaly {
    int    timestamp;
    double price;
    double movingAvg;
    double stdDev;
    double deviation;   // (price - MA) / stdDev
};

// ─────────────────────────────────────────────
//  Detect anomalies: |price - MA| > 2 * stdDev
// ─────────────────────────────────────────────
std::vector<Anomaly> detectAnomalies(const std::vector<double>& prices,
                                     const std::vector<double>& ma,
                                     const std::vector<double>& stddev) {
    std::vector<Anomaly> anomalies;
    for (int i = MA_PERIOD - 1; i < (int)prices.size(); ++i) {
        if (stddev[i] < 1e-9) continue;
        double dev = std::abs(prices[i] - ma[i]) / stddev[i];
        if (dev > ANOMALY_SIGMA) {
            anomalies.push_back({i + 1, prices[i], ma[i], stddev[i], dev});
        }
    }
    return anomalies;
}

// ─────────────────────────────────────────────
//  Buy / sell signal at each step
// ─────────────────────────────────────────────
std::string signal(double price, double ma) {
    if (ma == 0.0) return "HOLD";
    return (price < ma) ? "BUY" : (price > ma ? "SELL" : "HOLD");
}

// ─────────────────────────────────────────────
//  Export anomaly report to CSV
// ─────────────────────────────────────────────
void exportCSV(const std::vector<Anomaly>& anomalies) {
    std::ofstream file(OUTPUT_FILE);
    if (!file.is_open()) {
        std::cerr << "ERROR: could not open " << OUTPUT_FILE << " for writing.\n";
        return;
    }
    file << std::fixed << std::setprecision(4);
    file << "timestamp,price,moving_average,std_deviation,deviation_sigma\n";
    for (const auto& a : anomalies) {
        file << a.timestamp      << ","
             << a.price          << ","
             << a.movingAvg      << ","
             << a.stdDev         << ","
             << a.deviation      << "\n";
    }
    file.close();
    std::cout << "  Anomaly report written to: " << OUTPUT_FILE << "\n";
}

// ─────────────────────────────────────────────
//  Main
// ─────────────────────────────────────────────
int main() {
    std::srand(SEED);

    std::cout << "========================================\n";
    std::cout << "  MarketFlow — Real-Time Market Data\n";
    std::cout << "          Stream Processor\n";
    std::cout << "========================================\n\n";

    // 1. Generate price stream
    std::cout << "[1/4] Generating " << DATA_POINTS << " simulated price points...\n";
    std::vector<double> prices = generatePriceStream();

    // 2. Compute 20-period moving average
    std::cout << "[2/4] Computing " << MA_PERIOD << "-period rolling moving average...\n";
    std::vector<double> ma     = computeMovingAverage(prices);
    std::vector<double> stddev = computeRollingStdDev(prices);

    // 3. Detect anomalies
    std::cout << "[3/4] Running 2-sigma anomaly detection...\n";
    std::vector<Anomaly> anomalies = detectAnomalies(prices, ma, stddev);

    // 4. Print summary + signals (last 5 data points)
    std::cout << "\n--- Buy/Sell Signal Preview (last 5 points) ---\n";
    std::cout << std::fixed << std::setprecision(2);
    for (int i = (int)prices.size() - 5; i < (int)prices.size(); ++i) {
        std::cout << "  t=" << std::setw(5) << (i + 1)
                  << "  price=" << std::setw(8) << prices[i]
                  << "  MA=" << std::setw(8) << ma[i]
                  << "  signal=" << signal(prices[i], ma[i]) << "\n";
    }

    std::cout << "\n--- Anomaly Detection Summary ---\n";
    std::cout << "  Total data points : " << DATA_POINTS << "\n";
    std::cout << "  Anomalies flagged : " << anomalies.size() << "\n";
    std::cout << "  Anomaly rate      : "
              << std::setprecision(1)
              << (100.0 * anomalies.size() / DATA_POINTS) << "%\n";
    std::cout << "  Threshold         : " << ANOMALY_SIGMA << " standard deviations\n";

    // 5. Export CSV
    std::cout << "\n[4/4] Exporting anomaly report...\n";
    exportCSV(anomalies);

    std::cout << "\nDone.\n";
    return 0;
}
