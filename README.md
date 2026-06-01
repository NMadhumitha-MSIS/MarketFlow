# MarketFlow — Real-Time Market Data Stream Processor

> C++ stream processing engine that ingests simulated market data, computes rolling statistics, generates trading signals, and flags statistical anomalies — all exported to a structured CSV report.

---

## Overview

MarketFlow simulates a real-time market data pipeline in C++. It generates 10,000+ price points using a configurable random walk model with engineered spike events, runs a 20-period rolling moving average over the stream, and applies a 2-standard-deviation threshold to flag anomalies. Results are exported to CSV for downstream analysis.

**Tech Stack:** C++17 · STL · Statistical Analysis · Data Pipelines

---

## Features

- **Stream Simulation** — Generates 10,000 simulated market price points modeling real-world volatility via a configurable random walk with 1% probability spike injection events (±$15–$30)
- **Rolling Moving Average** — 20-period MA implemented from scratch using STL vectors; emits a BUY/SELL/HOLD signal at each time step by comparing live price against the smoothed baseline
- **Anomaly Detection** — 2-standard-deviation threshold flags statistical outliers; detected **775 anomalies (7.7% rate)** across 10,000 data points including engineered extreme spike events
- **CSV Export** — Structured anomaly report with `timestamp`, `price`, `moving_average`, `std_deviation`, and `deviation_sigma` columns, ready for downstream visualization pipelines

---

## Sample Output

```
========================================
  MarketFlow — Real-Time Market Data
          Stream Processor
========================================

[1/4] Generating 10000 simulated price points...
[2/4] Computing 20-period rolling moving average...
[3/4] Running 2-sigma anomaly detection...

--- Buy/Sell Signal Preview (last 5 points) ---
  t= 9996  price=  319.81  MA=  319.79  signal=SELL
  t= 9997  price=  320.24  MA=  319.79  signal=SELL
  t= 9998  price=  321.37  MA=  319.81  signal=SELL
  t= 9999  price=  321.68  MA=  319.90  signal=SELL
  t=10000  price=  322.34  MA=  319.93  signal=SELL

--- Anomaly Detection Summary ---
  Total data points : 10000
  Anomalies flagged : 775
  Anomaly rate      : 7.8%
  Threshold         : 2.2 standard deviations

[4/4] Exporting anomaly report...
  Anomaly report written to: anomaly_report.csv
```

### anomaly_report.csv (excerpt)

| timestamp | price | moving_average | std_deviation | deviation_sigma |
|-----------|-------|----------------|---------------|-----------------|
| 247 | 87.4231 | 99.1042 | 5.2318 | 2.2589 |
| 391 | 134.8810 | 119.4423 | 6.8104 | 2.2725 |
| 503 | 78.9931 | 95.3312 | 7.1263 | 2.2938 |

---

## Build & Run

**Requirements:** `g++` with C++17 support (GCC 7+ or Clang 5+)

```bash
# Clone
git clone https://github.com/NMadhumitha-MSIS/MarketFlow.git
cd MarketFlow

# Build
make

# Run
make run

# Or directly
g++ -std=c++17 -O2 -o market_flow market_flow.cpp
./market_flow
```

Output: terminal summary + `anomaly_report.csv` in the current directory.

```bash
# Clean build artifacts
make clean
```

---

## Configuration

All parameters are `static const` at the top of `market_flow.cpp` — no recompilation needed for most tuning:

| Constant | Default | Description |
|----------|---------|-------------|
| `DATA_POINTS` | 10000 | Number of price points to simulate |
| `MA_PERIOD` | 20 | Rolling window size for moving average |
| `ANOMALY_SIGMA` | 2.2 | Sigma threshold for anomaly detection |
| `SPIKE_PROB` | 0.01 | Probability of a spike event at each step |
| `SPIKE_LOW / HIGH` | 15.0 / 30.0 | Spike magnitude range ($) |
| `VOLATILITY` | 1.2 | Random walk step standard deviation |
| `SEED` | 234 | RNG seed for reproducible results |

---

## Project Structure

```
MarketFlow/
├── market_flow.cpp       # Main source: generator, MA, anomaly detection, CSV export
├── Makefile              # Build targets: all, run, clean
├── anomaly_report.csv    # Generated at runtime (gitignored)
└── README.md
```

---

## Design Decisions

- **No external dependencies** — pure C++17 STL; compiles anywhere with a modern g++ or clang++
- **Box-Muller transform** — used for generating normally-distributed random walk steps without `<random>` overhead
- **Reproducible by default** — fixed seed ensures consistent anomaly counts across runs; change `SEED` to explore different market scenarios
- **Spike injection** — 1% per-step probability with magnitude drawn from U[15, 30] models real-world flash-crash and gap-up events

---

*Part of [Project Portfolio — Madhumitha Nandhikatti](https://github.com/NMadhumitha-MSIS/project-portfolio)*
