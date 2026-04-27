#include <iostream>
#include <fstream>
#include <random>
#include <chrono>
#include <iomanip>
#include <vector>
#include <thread>
#include <string>
#include <sstream>
#include <mutex>

using namespace std;
using namespace chrono;

long long monte_carlo_batch(long long n_points, unsigned int seed) {
    mt19937_64 gen(seed);
    uniform_real_distribution<double> dis(0.0, 1.0);
    
    long long inside_circle = 0;
    for (long long i = 0; i < n_points; i++) {
        double x = dis(gen);
        double y = dis(gen);
        
        if (x*x + y*y <= 1.0) {
            inside_circle++;
        }
    }
    
    return inside_circle;
}

pair<double, double> calculate_pi_parallel(long long n_total, int n_threads) {
    auto start_time = high_resolution_clock::now();
    
    long long batch_size = n_total / n_threads;
    long long remainder = n_total % n_threads;
    
    vector<thread> threads;
    vector<long long> results(n_threads);
    
    random_device rd;
    
    for (int i = 0; i < n_threads; i++) {
        long long points_for_thread = batch_size + (i < remainder ? 1 : 0);
        unsigned int seed = rd() + i;
        
        threads.emplace_back([i, points_for_thread, seed, &results]() {
            results[i] = monte_carlo_batch(points_for_thread, seed);
        });
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    long long total_inside = 0;
    for (long long count : results) {
        total_inside += count;
    }
    
    double pi_estimate = 4.0 * total_inside / n_total;
    
    auto end_time = high_resolution_clock::now();
    duration<double> elapsed_time = end_time - start_time;
    
    return {pi_estimate, elapsed_time.count()};
}

string format_number(long long num) {
    string str = to_string(num);
    string result;
    int count = 0;
    for (int i = str.length() - 1; i >= 0; i--) {
        if (count == 3) {
            result = "_" + result;
            count = 0;
        }
        result = str[i] + result;
        count++;
    }
    return result;
}

void run_benchmarks() {
    vector<long long> n_values = {
        1000000LL,
        10000000LL,
        100000000LL,
        1000000000LL,
        10000000000LL,
        100000000000LL
    };
    
    vector<int> m_values = {1, 2, 4, 8, 16, 32, 64, 128};
    
    system("mkdir results 2>nul");
    
    ofstream csv_file("results/results.csv");
    csv_file << "N";
    for (int m : m_values) {
        csv_file << ",M=" << m;
    }
    csv_file << "\n";
    csv_file.close();
    
    int total_runs = n_values.size() * m_values.size();
    int current_run = 0;
    
    cout << "Start" << endl;
    cout << string(80, '=') << endl;
    
    for (long long n : n_values) {
        csv_file.open("results/results.csv", ios::app);
        csv_file << n;
        
        for (int m : m_values) {
            current_run++;
            cout << "\nRun " << current_run << "/" << total_runs << endl;
            cout << "N = " << format_number(n) << ", M = " << m << endl;
            
            auto [pi_value, exec_time] = calculate_pi_parallel(n, m);
            
            cout << "π ≈ " << fixed << setprecision(10) << pi_value << endl;
            cout << "Time: " << setprecision(4) << exec_time << " seconds" << endl;
            
            csv_file << "," << setprecision(4) << exec_time;
        }
        
        csv_file << "\n";
        csv_file.close();
        cout << string(80, '-') << endl;
    }
    
    cout << "\n" << string(80, '=') << endl;
    cout << "Results saved: results/results.csv" << endl;
    cout << string(80, '=') << endl;
    
    ifstream read_csv("results/results.csv");
    cout << "Results:\n" << endl;
    string line;
    while (getline(read_csv, line)) {
        cout << line << endl;
    }
    read_csv.close();
}

int main() {
    run_benchmarks();
    return 0;
}
