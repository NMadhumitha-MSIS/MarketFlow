#include <iostream>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cmath>    // NEW: for sqrt() and pow()
#include <fstream>    // for writing files

struct PricePoint {
    int timestamp;
    double price;
    double movingAvg;
    double stdDev;      // NEW: standard deviation
    bool isAnomaly;     // NEW: true if price spike detected
};

double generateNextPrice(double previousPrice) {
    double change = ((rand() % 400) - 200) / 100.0;
    
    // 1% chance of a big spike — simulates real market events
    if (rand() % 100 == 0) {
        change = ((rand() % 2) == 0) ? 15.0 : -15.0;
    }
    
    double newPrice = previousPrice + change;
    if (newPrice < 10.0) newPrice = 10.0;
    return newPrice;
}

double calculateMovingAverage(const std::vector<PricePoint>& stream, int currentIndex, int window) {
    if (currentIndex < window - 1) return 0.0;
    double sum = 0.0;
    for (int i = currentIndex - window + 1; i <= currentIndex; i++) {
        sum += stream[i].price;
    }
    return sum / window;
}

// NEW FUNCTION: calculates standard deviation over the window
// Standard deviation = how much prices are spread out from the average
double calculateStdDev(const std::vector<PricePoint>& stream, int currentIndex, int window) {
    if (currentIndex < window - 1) return 0.0;
    
    double avg = stream[currentIndex].movingAvg;
    double sumSquares = 0.0;
    
    for (int i = currentIndex - window + 1; i <= currentIndex; i++) {
        double diff = stream[i].price - avg;
        sumSquares += diff * diff;  // square the difference
    }
    
    return sqrt(sumSquares / window);  // square root of average
}

int main() {
    srand(time(0));
    
    printf("MarketFlow v1.0 starting...\n");
    printf("Generating market data stream with anomaly detection...\n\n");
    
    std::vector<PricePoint> stream;
    
    double currentPrice = 150.0;
    int totalPoints = 10000;
    int window = 20;
    double threshold = 2.0;  // flag if price is 2 std devs away
    
    // Generate prices
    for (int i = 0; i < totalPoints; i++) {
        PricePoint point;
        point.timestamp = i;
        point.price = generateNextPrice(currentPrice);
        point.movingAvg = 0.0;
        point.stdDev = 0.0;
        point.isAnomaly = false;
        currentPrice = point.price;
        stream.push_back(point);
    }
    
    // Calculate moving averages, std dev, and detect anomalies
    int anomalyCount = 0;
    for (int i = 0; i < totalPoints; i++) {
        stream[i].movingAvg = calculateMovingAverage(stream, i, window);
        stream[i].stdDev = calculateStdDev(stream, i, window);
        
        // Anomaly check: is price more than 2 std devs from average?
        if (stream[i].movingAvg > 0 && stream[i].stdDev > 0) {
            double deviation = abs(stream[i].price - stream[i].movingAvg);
            if (deviation > threshold * stream[i].stdDev) {
                stream[i].isAnomaly = true;
                anomalyCount++;
            }
        }
    }
    
    // Print anomalies only
    printf("=== ANOMALIES DETECTED ===\n");
    printf("%-10s %-12s %-12s %-10s %-10s\n", "Time", "Price", "MA(20)", "StdDev", "Deviation");
    printf("%-10s %-12s %-12s %-10s %-10s\n", "----", "-----", "------", "------", "---------");
    
    for (int i = 0; i < totalPoints; i++) {
        if (stream[i].isAnomaly) {
            double deviation = stream[i].price - stream[i].movingAvg;
            printf("T=%-8d $%-11.2f $%-11.2f %-10.2f %+.2f\n",
                stream[i].timestamp,
                stream[i].price,
                stream[i].movingAvg,
                stream[i].stdDev,
                deviation);
        }
    }
    
    // Summary
    printf("\n--- Summary ---\n");
    printf("Total Points  : %d\n", totalPoints);
    printf("Anomalies     : %d\n", anomalyCount);
    printf("Anomaly Rate  : %.2f%%\n", (double)anomalyCount / totalPoints * 100);
    
    double minPrice = stream[0].price;
    double maxPrice = stream[0].price;
    double sum = 0;
    for (PricePoint p : stream) {
        if (p.price < minPrice) minPrice = p.price;
        if (p.price > maxPrice) maxPrice = p.price;
        sum += p.price;
    }
    printf("Min Price     : $%.2f\n", minPrice);
    printf("Max Price     : $%.2f\n", maxPrice);
    printf("Avg Price     : $%.2f\n", sum / totalPoints);

    // Write anomalies to CSV file
    FILE* csvFile = fopen("anomalies_report.csv", "w");
    fprintf(csvFile, "timestamp,price,moving_avg,std_dev,deviation\n");
    
    for (int i = 0; i < totalPoints; i++) {
        if (stream[i].isAnomaly) {
            double deviation = stream[i].price - stream[i].movingAvg;
            fprintf(csvFile, "%d,%.2f,%.2f,%.2f,%.2f\n",
                stream[i].timestamp,
                stream[i].price,
                stream[i].movingAvg,
                stream[i].stdDev,
                deviation);
        }
    }
    
    fclose(csvFile);
    printf("\nAnomaly report saved to anomalies_report.csv\n");
    
    return 0;
}