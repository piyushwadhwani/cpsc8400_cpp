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

int N;
vector<int> best_order_global;
steady_clock::time_point global_start_time;

vector<int> get_neighbors(int i); // To be provided by grader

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

vector<int> greedy_randomized_construction(const vector<int>& connected_nodes,
                                           steady_clock::time_point start_time) {
    int k = connected_nodes.size();
    vector<int> unvisited(k), solution;
    iota(unvisited.begin(), unvisited.end(), 0);
    vector<bool> visited(k, false);

    int max_deg = -1;
    vector<int> high_deg;
    for (int i = 0; i < k; ++i) {
        int deg = safe_get_neighbors(connected_nodes[i]).size();
        if (deg > max_deg) {
            max_deg = deg;
            high_deg.clear();
            high_deg.push_back(i);
        } else if (deg == max_deg) {
            high_deg.push_back(i);
        }
    }
    int current = high_deg[rand() % high_deg.size()];
    solution.push_back(current);
    visited[current] = true;

    while (solution.size() < k) {
        if (duration_cast<milliseconds>(steady_clock::now() - start_time).count() > TIME_LIMIT_MS - 1000) {
            for (int i = 0; i < k; ++i)
                if (!visited[i]) solution.push_back(i);
            break;
        }

        vector<int> candidates;
        for (int i = 0; i < k; ++i)
            if (!visited[i]) candidates.push_back(i);
        shuffle(candidates.begin(), candidates.end(), default_random_engine(rand()));

        vector<pair<int, int>> scored;
        unordered_set<int> placed;
        for (int idx : solution) placed.insert(connected_nodes[idx]);

        for (int u : candidates) {
            int node_u = connected_nodes[u];
            int overlap = 0;
            for (int nbr : safe_get_neighbors(node_u)) {
                if (placed.count(nbr)) overlap++;
            }
            scored.emplace_back(overlap, u);
        }

        sort(scored.rbegin(), scored.rend());
        int max_score = scored.front().first;
        int threshold = max_score - ALPHA * max_score;

        vector<int> rcl;
        for (auto& [score, idx] : scored)
            if (score >= threshold)
                rcl.push_back(idx);

        int chosen = rcl[rand() % rcl.size()];
        solution.push_back(chosen);
        visited[chosen] = true;
    }

    return solution;
}

vector<int> bfs_fallback(const vector<int>& connected_nodes) {
    vector<bool> visited(N, false);
    vector<int> order;
    for (int u : connected_nodes) {
        if (!visited[u]) {
            queue<int> q;
            q.push(u);
            visited[u] = true;
            while (!q.empty()) {
                int v = q.front(); q.pop();
                order.push_back(v);
                for (int nbr : safe_get_neighbors(v)) {
                    if (!visited[nbr]) {
                        visited[nbr] = true;
                        q.push(nbr);
                    }
                }
            }
        }
    }
    return order;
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

pair<vector<int>, int> simulated_annealing(const vector<int>& order,
                                           steady_clock::time_point start_time) {
    vector<int> best = order;
    unordered_map<int, int> pos;
    for (int i = 0; i < order.size(); ++i)
        pos[order[i]] = i;
    int best_score = squared_wire_length_objective(order);
    int current_score = best_score;

    double T = 1000.0;
    const double cooling_rate = 0.995;
    const double T_min = 1e-3;

    while (T > T_min && duration_cast<milliseconds>(steady_clock::now() - start_time).count() < TIME_LIMIT_MS - 500) {
        int i = rand() % best.size();
        int j = rand() % best.size();
        if (i == j) continue;
        if (i > j) swap(i, j);
        int u = best[i], v = best[j];
        int delta = incremental_change(pos, u, v);
        if (delta < 0 || ((double)rand() / RAND_MAX) < exp(-delta / T)) {
            swap(best[i], best[j]);
            swap(pos[u], pos[v]);
            current_score += delta;
            if (current_score < best_score) {
                best_score = current_score;
            }
        }
        T *= cooling_rate;
    }

    return {best, best_score};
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
        vector<int> order = bfs_fallback(connected_nodes);
        for (int u : disconnected_nodes) order.push_back(u);
        best_order_global = order;
        return {order, squared_wire_length_objective(order)};
    }

    int best_score = INT_MAX;
    vector<int> best_order;

    while (duration_cast<milliseconds>(steady_clock::now() - start_time).count() < TIME_LIMIT_MS - 1000) {
        auto indices = greedy_randomized_construction(connected_nodes, start_time);
        vector<int> order;
        for (int idx : indices) order.push_back(connected_nodes[idx]);
        auto [improved, score] = simulated_annealing(order, start_time);
        if (score < best_score) {
            best_score = score;
            best_order = improved;
        }
    }

    shuffle(disconnected_nodes.begin(), disconnected_nodes.end(), default_random_engine(rand()));
    best_order.insert(best_order.end(), disconnected_nodes.begin(), disconnected_nodes.end());
    best_order_global = best_order;
    return {best_order, best_score};
}

int main() {
    signal(SIGSEGV, handle_signal);
    signal(SIGABRT, handle_signal);

    
    if (getenv("N") != NULL) N = atoi(getenv("N"));
    global_start_time = steady_clock::now();

    try {
        auto [best_order, best_cost] = grasp(N);
        for (int i = 0; i < N; ++i)
            cout << best_order[i] << " ";
        if (N>=5000) {
        cout << "\n";
        cout << "Score (wire length): " << squared_wire_length_objective(best_order) << "\n";
        cout << "Connected components: " << count_connected_components() << "\n";
              cout << "Crash. Last 30 nodes:\n";
        for (int i = max(0, N - 30); i < N; ++i)
            cout << best_order_global[i] << " ";
        cout << "\n";
        }
    } catch (...) {
        if (N>=5000) {
        }
  
    }
    return 0;
}
