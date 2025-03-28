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

// ⛓️ Relaxation-based init with time budget (simulates spring forces)
vector<int> spring_relaxation_initial_order(double max_time = 0.5) {
    vector<double> position(N, 0.0), next_position(N, 0.0);
    for (int i = 0; i < N; ++i)
        position[i] = rand() / (double)RAND_MAX;

    auto start = chrono::high_resolution_clock::now();
    int iterations = 0;

    while (true) {
        for (int i = 0; i < N; ++i) {
            const auto& nbrs = neighbors[i];
            if (nbrs.empty()) {
                next_position[i] = position[i];
                continue;
            }
            double avg = 0.0;
            for (int j : nbrs) avg += position[j];
            next_position[i] = avg / nbrs.size();
        }
        position.swap(next_position);
        iterations++;

        if (iterations % 5 == 0) {
            double elapsed = chrono::duration<double>(chrono::high_resolution_clock::now() - start).count();
            if (elapsed > max_time) break;
        }
    }

    vector<pair<double, int>> ranked(N);
    for (int i = 0; i < N; ++i)
        ranked[i] = {position[i], i};

    sort(ranked.begin(), ranked.end());

    vector<int> order(N);
    for (int i = 0; i < N; ++i)
        order[i] = ranked[i].second;

    return order;
}


vector<int> relaxation_with_smart_rounding(int iterations = 50, double epsilon = 1e-6) {
    vector<double> position(N);
    vector<double> next(N, 0.0);
    vector<int> degree(N);

    // Initial random position
    for (int i = 0; i < N; ++i) {
        position[i] = rand() / (double)RAND_MAX;
        degree[i] = neighbors[i].size();
    }

    // Laplacian smoothing
    for (int it = 0; it < iterations; ++it) {
        for (int i = 0; i < N; ++i) {
            if (degree[i] == 0) {
                next[i] = position[i]; // Isolated node
                continue;
            }
            double sum = 0.0;
            for (int j : neighbors[i])
                sum += position[j];
            next[i] = sum / degree[i];
        }
        position.swap(next);
    }

    // Build BFS index for tie-breaking
    vector<int> bfs_index(N, N);
    vector<bool> visited(N, false);
    queue<int> q;

    int start = max_element(degree.begin(), degree.end()) - degree.begin();
    q.push(start);
    visited[start] = true;
    bfs_index[start] = 0;
    int idx = 1;

    while (!q.empty()) {
        int curr = q.front(); q.pop();
        for (int nbr : neighbors[curr]) {
            if (!visited[nbr]) {
                visited[nbr] = true;
                bfs_index[nbr] = idx++;
                q.push(nbr);
            }
        }
    }

    // Smart sorting: relaxed value + tie-breaking
    vector<int> order(N);
    iota(order.begin(), order.end(), 0);
    sort(order.begin(), order.end(), [&](int a, int b) {
        if (abs(position[a] - position[b]) > epsilon)
            return position[a] < position[b];
        if (degree[a] != degree[b])
            return degree[a] > degree[b]; // higher degree = more central
        return bfs_index[a] < bfs_index[b]; // earlier in BFS = closer to core
    });

    return order;
}

vector<int> spectral_initial_order(int max_iters = 100, double tol = 1e-6) {
    vector<double> x(N, 1.0); // Initial guess (not orthogonal to eigenvectors)
    vector<double> x_new(N, 0.0);
    vector<double> degrees(N);
    for (int i = 0; i < N; ++i)
        degrees[i] = neighbors[i].size();

    // Orthogonalize against trivial eigenvector (all 1s)
    double mean = accumulate(x.begin(), x.end(), 0.0) / N;
    for (int i = 0; i < N; ++i)
        x[i] -= mean;

    for (int iter = 0; iter < max_iters; ++iter) {
        // x_new = L * x = D * x - A * x
        fill(x_new.begin(), x_new.end(), 0.0);

        for (int i = 0; i < N; ++i) {
            x_new[i] += degrees[i] * x[i]; // D * x
            for (int j : neighbors[i]) {
                x_new[i] -= x[j]; // -A * x
            }
        }

        // Normalize
        double norm = sqrt(inner_product(x_new.begin(), x_new.end(), x_new.begin(), 0.0));
        if (norm < 1e-10) break; // zero vector

        for (int i = 0; i < N; ++i)
            x_new[i] /= norm;

        // Check for convergence
        double dot = inner_product(x.begin(), x.end(), x_new.begin(), 0.0);
        if (1.0 - abs(dot) < tol) break;

        x.swap(x_new);
    }

    // Sort nodes by their Fiedler values
    vector<pair<double, int>> ranked(N);
    for (int i = 0; i < N; ++i)
        ranked[i] = {x[i], i};

    sort(ranked.begin(), ranked.end());

    vector<int> order(N);
    for (int i = 0; i < N; ++i)
        order[i] = ranked[i].second;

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
            double elapsed = chrono::duration<double>(chrono::high_resolution_clock::now() - start_time).count();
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
        neighbors[i] = _get_neighbors(i); // Replace with get_neighbors(i) on submission

    auto relax_start = chrono::high_resolution_clock::now();
    vector<int> init_order = spring_relaxation_initial_order();
    double relax_time = chrono::duration<double>(chrono::high_resolution_clock::now() - relax_start).count();

    vector<int> best_order = simulated_annealing(init_order, 4.5-relax_time );

    for (int i = 0; i < N; i++)
        cout << best_order[i] << " ";
    cout << endl;
}


