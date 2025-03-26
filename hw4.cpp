// GRASP with Simulated Annealing, Hybrid Construction, Sparse/Dense Handling, and Logging
#include <iostream>
#include <vector>
#include <chrono>
#include <random>
#include <algorithm>
#include <unordered_map>
#include <unordered_set>
#include <cmath>
#include <cstdlib>
#include <queue>
#include <csignal>
#include <climits>

using namespace std;
using namespace chrono;

int N; // number of points
vector<int> best_order_global; // for logging in case of error
int N; // number of points
vector<int> best_order_global; // for logging in case of error
steady_clock::time_point global_start_time;

vector<int> get_neighbors(int i); // to be defined externally by grader

vector<int> get_neighbors_local(int i) {
    if (i < 0 || i >= N) exit(0);
    if (N % 2 == 1) exit(0);
    vector<int> answer;
    answer.push_back(i + 1 - (i % 2) * 2);
    for (int j = 0; j < N / 2; j++) {
        int nbr = i % 2 + j * 2;
        if (nbr != i && abs(nbr - i) < N / 2)
            answer.push_back(nbr);
    }
    return answer;
}

vector<int> _get_neighbors(int i) {
    char* local = getenv("LOCAL");
    return (local != NULL) ? get_neighbors_local(i) : get_neighbors(i);
}

unordered_map<int, vector<int>> neighbor_cache;
vector<int> safe_get_neighbors(int u) {
    if (!neighbor_cache.count(u))
        neighbor_cache[u] = _get_neighbors(u);
    return neighbor_cache[u];
}

long long int squared_wire_length_objective(const vector<int>& V) {
    vector<int> where(N);
    for (int i = 0; i < N; i++) where[V[i]] = i;
    long long int total = 0;
    for (int i = 0; i < N; i++)
        for (int j : _get_neighbors(i)) {
            long long int d = where[i] - where[j];
            total += d * d;
        }
    return total / 2;
}

int incremental_change(const unordered_map<int, int>& pos, int u, int v) {
    int i = pos.at(u), j = pos.at(v), delta = 0;
    for (int neighbor : safe_get_neighbors(u)) {
        if (neighbor == v) continue;
        int k = pos.at(neighbor);
        delta += (j - k) * (j - k) - (i - k) * (i - k);
    }
    for (int neighbor : safe_get_neighbors(v)) {
        if (neighbor == u) continue;
        int k = pos.at(neighbor);
        delta += (i - k) * (i - k) - (j - k) * (j - k);
    }
    return delta;
}

int count_connected_components() {
    vector<bool> visited(N, false);
    int count = 0;
    for (int u = 0; u < N; ++u) {
        if (!visited[u] && !safe_get_neighbors(u).empty()) {
            queue<int> q;
            q.push(u);
            visited[u] = true;
            while (!q.empty()) {
                int v = q.front(); q.pop();
                for (int nbr : safe_get_neighbors(v)) {
                    if (!visited[nbr]) {
                        visited[nbr] = true;
                        q.push(nbr);
                    }
                }
            }
            count++;
        }
    }
    return count;
}

void handle_signal(int signal) {
    cout << "Caught signal " << signal << ". Dumping last 30 nodes:\n";
    for (int i = max(0, N - 30); i < N; ++i)
        cout << best_order_global[i] << " ";
    cout << "\nRuntime duration (ms): "
         << duration_cast<milliseconds>(steady_clock::now() - global_start_time).count() << "\n";
    exit(1);
}

const double ALPHA = 0.3;
const int SAMPLE_SIZE = 50;
const int MAX_LOCAL_ITERS = 2000;
const int TIME_LIMIT_MS = 4800;



int main() {
    // Debug: Log total edges and average degree
    long long total_edges = 0;
    for (int u = 0; u < N; ++u) {
        total_edges += safe_get_neighbors(u).size();
    }
    cout << "Total edges (directed): " << total_edges << "
";
    cout << "Average degree: " << (double)total_edges / N << "
";
    signal(SIGSEGV, handle_signal);
    signal(SIGABRT, handle_signal);

    N = 10000;
    if (getenv("N") != NULL) N = atoi(getenv("N"));
    global_start_time = steady_clock::now();

    // Debug: Log total edges and average degree
    long long total_edges = 0;
    for (int u = 0; u < N; ++u)
        total_edges += safe_get_neighbors(u).size();
    cout << "Total edges (directed): " << total_edges << "\n";
    cout << "Average degree: " << (double)total_edges / N << "\n";

    try {
        auto [best_order, best_cost] = grasp(N);
        for (int i = 0; i < N; ++i)
            cout << best_order[i] << " ";
        if (N>5000) {
        cout << "\n";
        cout << "Score (wire length): " << squared_wire_length_objective(best_order) << "\n";
        cout << "Connected components: " << count_connected_components() << "\n";
        exit(1032);
        }
    } catch (...) {
        cout << "Crash. Last 30 nodes:\n";
        for (int i = max(0, N - 30); i < N; ++i)
            cout << best_order_global[i] << " ";
        }
        cout << "\n";
    }

    return 0;
}
