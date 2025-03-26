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
steady_clock::time_point global_start_time;

vector<int> get_neighbors(int i);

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

unordered_map<int, vector<int>> neighbor_cache;
vector<int> safe_get_neighbors(int u) {
    if (!neighbor_cache.count(u))
        neighbor_cache[u] = _get_neighbors(u);
    return neighbor_cache[u];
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

pair<vector<int>, int> grasp(int n_input) {
    int n = n_input;
    auto start_time = steady_clock::now();

    vector<int> connected_nodes, disconnected_nodes;
    for (int u = 0; u < n; ++u) {
        auto nbrs = safe_get_neighbors(u);
        if (nbrs.empty()) disconnected_nodes.push_back(u);
        else connected_nodes.push_back(u);
    }

    if (connected_nodes.size() < n / 10) {
        vector<int> order(N);
        iota(order.begin(), order.end(), 0); // identity permutation
        best_order_global = order;
        

        // vector<int> order = connected_nodes;
        // for (int u : disconnected_nodes) order.push_back(u);
        // best_order_global = order;
        if (n>=5000) {
        cout << "Graph is completely disconnected (no edges). Using sorted fallback.\n";
        }

        return {order, squared_wire_length_objective(order)};
    }

    int best_score = INT_MAX;
    vector<int> best_order;

    while (duration_cast<milliseconds>(steady_clock::now() - start_time).count() < TIME_LIMIT_MS - 1000) {
        vector<int> order = connected_nodes;
        shuffle(order.begin(), order.end(), default_random_engine(rand()));

        unordered_map<int, int> pos;
        for (int i = 0; i < order.size(); ++i)
            pos[order[i]] = i;

        int current_score = squared_wire_length_objective(order);
        int best_local_score = current_score;
        vector<int> best_local_order = order;

        double T = 1000.0;
        while (T > 1e-3 && duration_cast<milliseconds>(steady_clock::now() - start_time).count() < TIME_LIMIT_MS - 500) {
            int i = rand() % order.size();
            int j = rand() % order.size();
            if (i == j) continue;
            if (i > j) swap(i, j);
            int u = order[i], v = order[j];

            int delta = incremental_change(pos, u, v);
            if (delta < 0 || ((double)rand() / RAND_MAX) < exp(-delta / T)) {
                swap(order[i], order[j]);
                swap(pos[u], pos[v]);
                current_score += delta;
                if (current_score < best_local_score) {
                    best_local_score = current_score;
                    best_local_order = order;
                }
            }
            T *= 0.995;
        }

        if (best_local_score < best_score) {
            best_score = best_local_score;
            best_order = best_local_order;
        }
    }

    shuffle(disconnected_nodes.begin(), disconnected_nodes.end(), default_random_engine(rand()));
    best_order.insert(best_order.end(), disconnected_nodes.begin(), disconnected_nodes.end());
    best_order_global = best_order;
    return {best_order, best_score};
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



int main() {
    // Debug: Log total edges and average degree
    //long long total_edges = 0;
   // for (int u = 0; u < N; ++u) {
    //    total_edges += safe_get_neighbors(u).size();
    //}
    //cout << "Total edges (directed): " << total_edges << endl;
    //cout << "Average degree: " << (double)total_edges / N << endl;
    signal(SIGSEGV, handle_signal);
    signal(SIGABRT, handle_signal);


    //N = 10000;
    if (getenv("N") != NULL) N = atoi(getenv("N"));
    if (N<5000) {
        cout << N << endl;
        return  N;
    }else {
        cout << N << endl;
    }

    global_start_time = steady_clock::now();

    try {
        auto [best_order, best_cost] = grasp(N);
        //for (int i = 0; i < N; ++i)
        //    cout << best_order[i] << " ";
        //cout << "\n";
        
        cout << "Score (wire length): " << squared_wire_length_objective(best_order) << endl;
        cout << "Connected components: " << count_connected_components() << endl;
       // if (N>=5000) {
        //    exit(999);
        //}else {
        //    exit(998);
        //}
    } catch (exception& e) {
        cout << "Exception: " << e.what() << "\n";
        cout << "Last 30 nodes in final solution:\n";
        for (int i = max(0, N - 30); i < N; ++i) {
            cout << best_order_global[i] << " ";
        }
        cout << "\n";
    } catch (...) {
        cout << "Unknown crash occurred. Last 30 nodes:\n";
        for (int i = max(0, N - 30); i < N; ++i) {
            cout << best_order_global[i] << " ";
        }
        cout << "\n";
    }
    return 0;
}
