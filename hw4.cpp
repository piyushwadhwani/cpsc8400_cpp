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
#include <climits>
using namespace std;

int N; // number of points

vector<int> get_neighbors(int i);
vector<int> get_neighbors_local(int i) {
    if (i < 0 || i >= N) {
        cout << "get_neighbors_local: Invalid point index!\n"; exit(0);
    }
    if (N % 2 == 1) {
        cout << "get_neighbors_local: Please set N to an even value.\n"; exit(0);
    }
    vector<int> answer;
    answer.push_back(i + 1 - (i % 2) * 2);
    for (int j = 0; j < N / 2; j++) {
        int nbr = i % 2 + j * 2;
        if (nbr != i && abs(nbr - i) < N / 2) answer.push_back(nbr);
    }
    return answer;
 }

vector<int> _get_neighbors(int i)
{
    // return get_neighbors_local(i);
    char *local = getenv("LOCAL");

    if (local != NULL)
    {

        return get_neighbors_local(i);
    }
    else
    {
        return get_neighbors(i);
    }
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

// Degree-based greedy ordering (alternating ends)
vector<int> greedy_initial_order() {
    vector<pair<int, int>> degree(N);
    for (int i = 0; i < N; ++i)
        degree[i] = make_pair(-(int)neighbors[i].size(), i); // high degree first
    sort(degree.begin(), degree.end());

    vector<int> order(N);
    int left = 0, right = N - 1;
    bool toggle = true;
    for (int k = 0; k < N; ++k) {
        int node = degree[k].second;
        if (toggle) order[left++] = node;
        else order[right--] = node;
        toggle = !toggle;
    }
    return order;
}

// BFS ordering, prioritizing high-degree neighbors
vector<int> bfs_degree_initial_order() {
    vector<int> degree(N);
    for (int i = 0; i < N; ++i) {
        degree[i] = neighbors[i].size();
    }

    int start = max_element(degree.begin(), degree.end()) - degree.begin();
    vector<bool> visited(N, false);
    vector<int> order;
    priority_queue<pair<int, int>> q;

    visited[start] = true;
    q.push({degree[start], start});

    while (!q.empty()) {
        int curr = q.top().second;
        q.pop();
        order.push_back(curr);
        for (int nbr : neighbors[curr]) {
            if (!visited[nbr]) {
                visited[nbr] = true;
                q.push({degree[nbr], nbr});
            }
        }
    }

    // Add disconnected nodes
    for (int i = 0; i < N; ++i) {
        if (!visited[i])
            order.push_back(i);
    }

    return order;
}

vector<int> simulated_annealing(vector<int> order, double time_limit) {
    vector<int> pos(N);
    for (int i = 0; i < N; i++) pos[order[i]] = i;

    vector<int> best_order = order;
    vector<int> best_pos = pos;
    long long best_cost = squared_wire_length_objective(order);
    long long curr_cost = best_cost;

    auto start_time = chrono::high_resolution_clock::now();

    double T = 1000, T_min = 1e-4, alpha = 0.995;
    int iter = 0, check_interval = 500;

    mt19937 rng((unsigned int)chrono::steady_clock::now().time_since_epoch().count());
    uniform_int_distribution<int> dist(0, N - 1);
    uniform_real_distribution<double> prob(0.0, 1.0);

    while (true) {
        int i = dist(rng), j = dist(rng);
        if (i == j) continue;
        int a = order[i], b = order[j];

        long long delta = 0;
        for (int u : neighbors[a]) {
            if (u == b) continue;
            long long before = pos[a] - pos[u];
            long long after = pos[b] - pos[u];
            delta += after * after - before * before;
        }
        for (int u : neighbors[b]) {
            if (u == a) continue;
            long long before = pos[b] - pos[u];
            long long after = pos[a] - pos[u];
            delta += after * after - before * before;
        }

        if (delta < 0 || prob(rng) < exp(-delta / T)) {
            swap(order[i], order[j]);
            swap(pos[a], pos[b]);
            curr_cost += delta;
            if (curr_cost < best_cost) {
                best_cost = curr_cost;
                best_order = order;
                best_pos = pos;
            }
        }

        T *= alpha;
        if (T < T_min) T = 1000;

        iter++;
        if (iter % check_interval == 0) {
            auto elapsed = chrono::duration<double>(chrono::high_resolution_clock::now() - start_time).count();
            if (elapsed > time_limit) break;
        }
    }

    return best_order;
}

int main() {
    N = 20;
    if (getenv("N") != NULL) N = atoi(getenv("N"));

    neighbors.resize(N);
    for (int i = 0; i < N; i++)
        neighbors[i] = get_neighbors_local(i); // Replace with get_neighbors(i) on submission

    mt19937 rng((unsigned int)chrono::steady_clock::now().time_since_epoch().count());

    vector<int> best_overall;
    long long best_cost = LLONG_MAX;

    const int restarts = 3;
    const double time_per_run = 4.0 / restarts;

    for (int r = 0; r < restarts; ++r) {
        vector<int> init_order;
        if (r == 0) init_order = bfs_degree_initial_order();
        else if (r == 1) init_order = greedy_initial_order();
        else {
            init_order = bfs_degree_initial_order();
            shuffle(init_order.begin(), init_order.end(), rng);
        }

        vector<int> result = simulated_annealing(init_order, time_per_run);
        long long cost = squared_wire_length_objective(result);
        if (cost < best_cost) {
            best_cost = cost;
            best_overall = result;
        }
    }

    for (int i = 0; i < N; i++)
        cout << best_overall[i] << " ";
    cout << endl;
}