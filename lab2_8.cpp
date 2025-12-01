#include <iostream>
#include <vector>
#include <algorithm>
#include <execution>
#include <chrono>
#include <thread>
#include <random>

using namespace std;

template <typename Func>
double measureTime(Func f) {
    auto start = chrono::high_resolution_clock::now();
    f();
    auto end = chrono::high_resolution_clock::now();
    return chrono::duration<double, milli>(end - start).count();
}

vector<int> generateData(int size) {
    vector<int> data(size);
    mt19937 gen(42);
    uniform_int_distribution<int> dist(0, 100);
    for (int& x : data) x = dist(gen);
    return data;
}

void runCustomParallel(vector<int>& data, int K) {
    int size = data.size();
    vector<thread> threads;
    int chunk = size / K;

    for (int i = 0; i < K; ++i) {
        int start = i * chunk;
        int end = (i == K - 1) ? size : (i + 1) * chunk;

        threads.emplace_back([&data, start, end]() {
            replace_if(data.begin() + start, data.begin() + end,
                [](int n) { return n % 2 == 0; }, 999);
            });
    }
    for (auto& t : threads) t.join();
}

double testStandard(const vector<int>& originalData) {
    vector<int> d1 = originalData;
    double t_seq = measureTime([&]() {
        replace_if(execution::seq, d1.begin(), d1.end(), [](int n) { return n % 2 == 0; }, 999);
        });
    cout << "STD seq: " << t_seq << " ms" << endl;

    vector<int> d2 = originalData;
    double t_par = measureTime([&]() {
        replace_if(execution::par, d2.begin(), d2.end(), [](int n) { return n % 2 == 0; }, 999);
        });
    cout << "STD par: " << t_par << " ms" << endl;

    return t_seq;
}

void testCustomBenchmarks(const vector<int>& originalData, double t_seq) {
    cout << "\nK\tTime(ms)\tSpeedup" << endl;

    int cores = thread::hardware_concurrency();
    vector<int> k_values = { 1, 2, 4, 8, 16, 32 };

    if (find(k_values.begin(), k_values.end(), cores) == k_values.end()) {
        k_values.push_back(cores);
        sort(k_values.begin(), k_values.end());
    }

    double best_time = 999999.0;
    int best_k = 0;

    for (int K : k_values) {
        vector<int> work_data = originalData;

        double t_custom = measureTime([&]() {
            runCustomParallel(work_data, K);
            });

        cout << K << "\t" << (int)t_custom << "\t\t" << (t_seq / t_custom) << "x" << endl;

        if (t_custom < best_time) {
            best_time = t_custom;
            best_k = K;
        }
    }

    cout << "\nBest K: " << best_k << endl;
    cout << "Ratio: " << (double)best_k / cores << endl;
}

int main() {
    const int SIZE = 50000000;

    cout << "Generating data..." << endl;
    vector<int> data = generateData(SIZE);

    cout << "Hardware threads: " << thread::hardware_concurrency() << endl;

    double t_seq = testStandard(data);
    testCustomBenchmarks(data, t_seq);

    return 0;
}