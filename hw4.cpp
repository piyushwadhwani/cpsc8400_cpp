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

// Improved Initial Order using BFS from high-degree node
vector<int> bfs_initial_order() {
    vector<int> degree(N);
    for (int i = 0; i < N; ++i) {
        degree[i] = neighbors[i].size();
    }

    int start = max_element(degree.begin(), degree.end()) - degree.begin();
    vector<bool> visited(N, false);
    vector<int> order;
    queue<int> q;

    visited[start] = true;
    q.push(start);

    while (!q.empty()) {
        int curr = q.front(); q.pop();
        order.push_back(curr);
        for (int nbr : neighbors[curr]) {
            if (!visited[nbr]) {
                visited[nbr] = true;
                q.push(nbr);
            }
        }
    }

    // Add disconnected nodes if any
    for (int i = 0; i < N; ++i) {
        if (!visited[i]) {
            order.push_back(i);
        }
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
    uniform_int_distribution<int> dist(0, N - 6); // leave room for block
    uniform_int_distribution<int> jump(0, N - 1);
    uniform_real_distribution<double> prob(0.0, 1.0);

    const int block_size = 5;

    while (true) {
        int start_idx = dist(rng);
        int insert_idx = jump(rng);

        // Avoid inserting into the block itself
        if (insert_idx >= start_idx && insert_idx <= start_idx + block_size) continue;

        // Extract block
        vector<int> block(order.begin() + start_idx, order.begin() + start_idx + block_size);

        // Create new order with block inserted elsewhere
        vector<int> new_order;
        for (int i = 0; i < N; i++) {
            if (i == insert_idx) {
                new_order.insert(new_order.end(), block.begin(), block.end());
            }
            if (i < start_idx || i >= start_idx + block_size)
                new_order.push_back(order[i]);
        }

        // Compute new position map
        vector<int> new_pos(N);
        for (int i = 0; i < N; i++) new_pos[new_order[i]] = i;

        // Compute delta efficiently
        long long new_cost = 0;
        for (int i = 0; i < block_size; i++) {
            int a = block[i];
            for (int u : neighbors[a]) {
                int d = new_pos[a] - new_pos[u];
                new_cost += 1LL * d * d;
            }
        }

        for (int i = 0; i < block_size; i++) {
            int a = block[i];
            for (int u : neighbors[a]) {
                int d = pos[a] - pos[u];
                curr_cost -= 1LL * d * d;
            }
        }

        curr_cost /= 2;
        new_cost /= 2;

        long long delta = new_cost - curr_cost;

        if (delta < 0 || prob(rng) < exp(-delta / T)) {
            order = new_order;
            pos = new_pos;
            curr_cost = new_cost;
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
    N = 10000;
    if (getenv("N") != NULL) N = atoi(getenv("N"));

    neighbors.resize(N);
    for (int i = 0; i < N; i++)
        neighbors[i] = _get_neighbors(i); // Use get_neighbors(i) when submitting

    vector<int> init_order = bfs_initial_order();
    vector<int> best_order = simulated_annealing(init_order, 4.5); // C++ = 4s

    for (int i = 0; i < N; i++)
        cout << best_order[i] << " ";
    cout << endl;
}