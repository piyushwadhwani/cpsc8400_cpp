#include <iostream>
#include <vector>
#include <iomanip>
#include <chrono>
#include <random>
#include <algorithm>
#include <cstdlib>
#include <cmath>
#include <queue>
#include <set>
using namespace std;

// Global vars
int N;  // num points

// Forward declaration
vector<int> get_neighbors(int i);

// Local implementation for testing
vector<int> get_neighbors_local(int i) {
    if (i < 0 || i >= N) {
        cout << "get_neighbors_local: Invalid point index!\n";
        exit(0);
    }
    if (N % 2 == 1) {
        cout << "get_neighbors_local: N must be even\n";
        exit(0);
    }
    
    vector<int> res;
    res.push_back(i + 1 - (i % 2) * 2);
    
    // Get other neighbors
    for (int j = 0; j < N / 2; j++) {
        int next = i % 2 + j * 2;
        if (next != i && abs(next - i) < N / 2) {
            res.push_back(next);
        }
    }
    return res;
}

// Wrapper to handle local vs production
vector<int> _get_neighbors(int i) {
    char *local = getenv("LOCAL");
    return local ? get_neighbors_local(i) : get_neighbors(i);
}

vector<vector<int>> neighbors;



long long squared_wire_length_objective(const vector<int>& V) {
    vector<int> where(N);
    for (int i = 0; i < N; i++) where[V[i]] = i;
    long long total = 0;
    for (int i = 0; i < N; i++) {
        for (int j : neighbors[i]) {
            long long d = where[i] - where[j];
            total += d * d;
        }
    }
    return total / 2;
}

// TODO: Try different initialization methods
vector<int> init_placement(double time_limit = 0.5) {
    // Use spring relaxation for initial placement
    vector<double> curr_pos(N), next_pos(N);
    for (int i = 0; i < N; i++) {
        curr_pos[i] = rand() / (double)RAND_MAX;
    }

    auto start = chrono::high_resolution_clock::now();
    int iters = 0;

    // Main relaxation loop
    while (true) {
        for (int i = 0; i < N; i++) {
            auto& adj = neighbors[i];
            if (adj.empty()) {
                next_pos[i] = curr_pos[i];
                continue;
            }
            
            // Average neighbor positions
            double sum = 0;
            for (int j : adj) {
                sum += curr_pos[j];
            }
            next_pos[i] = sum / adj.size();
        }
        
        swap(curr_pos, next_pos);
        
        // Check time limit every few iterations
        if (++iters % 5 == 0) {
            double elapsed = chrono::duration<double>(
                chrono::high_resolution_clock::now() - start).count();
            if (elapsed > time_limit) break;
        }
    }

    // Convert positions to ordering
    vector<pair<double, int>> sorted(N);
    for (int i = 0; i < N; i++) {
        sorted[i] = {curr_pos[i], i};
    }
    sort(sorted.begin(), sorted.end());

    vector<int> order(N);
    for (int i = 0; i < N; i++) {
        order[i] = sorted[i].second;
    }
    return order;
}

// Simulated annealing optimization
// TODO: Tune parameters based on input size
vector<int> optimize_placement(vector<int> init, double max_time) {
    vector<int> pos(N);
    for (int i = 0; i < N; i++) {
        pos[init[i]] = i;
    }

    auto best_sol = init;
    auto curr_pos = pos;
    long long best_cost = squared_wire_length_objective(init);
    long long curr_cost = best_cost;

    auto start = chrono::high_resolution_clock::now();
    
    // SA params - might need tuning
    double temp = 1000;
    double min_temp = 1e-4;
    double cool_rate = 0.995;
    
    int iters = 0;
    const int CHECK_FREQ = 500;

    mt19937 rng(chrono::steady_clock::now().time_since_epoch().count());
    uniform_int_distribution<int> pos_dist(0, N-1);
    uniform_real_distribution<double> prob_dist(0, 1);

    while (true) {
        // Pick random swap
        int p1 = pos_dist(rng), p2 = pos_dist(rng);
        if (p1 == p2) continue;
        
        int v1 = init[p1], v2 = init[p2];

        // Calculate cost delta
        long long delta = 0;
        for (int u : neighbors[v1]) {
            if (u == v2) continue;
            long long old_dist = pos[v1] - pos[u];
            long long new_dist = pos[v2] - pos[u];
            delta += new_dist * new_dist - old_dist * old_dist;
        }
        for (int u : neighbors[v2]) {
            if (u == v1) continue;
            long long old_dist = pos[v2] - pos[u];
            long long new_dist = pos[v1] - pos[u];
            delta += new_dist * new_dist - old_dist * old_dist;
        }

        // Accept if better or probabilistically
        if (delta < 0 || prob_dist(rng) < exp(-delta / temp)) {
            swap(init[p1], init[p2]);
            swap(pos[v1], pos[v2]);
            curr_cost += delta;
            
            if (curr_cost < best_cost) {
                best_cost = curr_cost;
                best_sol = init;
                curr_pos = pos;
            }
        }

        // Cool down
        temp *= cool_rate;
        if (temp < min_temp) {
            temp = 1000;  // Reheat
        }

        // Check time limit periodically
        if (++iters % CHECK_FREQ == 0) {
            double elapsed = chrono::duration<double>(
                chrono::high_resolution_clock::now() - start).count();
            if (elapsed > max_time) break;
        }
    }

    return best_sol;
}

int main() {
    // Init problem size
    N = 20;  // default
    if (getenv("N")) {
        N = atoi(getenv("N"));
    }

    // Build neighbor lists
    neighbors.resize(N);
    for (int i = 0; i < N; i++) {
        neighbors[i] = _get_neighbors(i);
    }

    // Run optimization
    auto initial = init_placement();
    auto result = optimize_placement(initial, 4.3);

    // Output result
    for (int x : result) {
        cout << x << " ";
    }
    cout << endl;
    
    return 0;
}
