// Optimized GRASP with Simulated Annealing and High-Degree Seeding
#include <iostream>
#include <vector>
#include <chrono>
#include <random>
#include <algorithm>
#include <unordered_map>
#include <cmath>
#include <cstdlib>
#include <queue>

using namespace std;
using namespace chrono;

int N; // number of points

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

long long int squared_wire_length_objective(vector<int>& V) {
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

int compute_objective(const vector<int>& order) {
    unordered_map<int, int> pos;
    for (int i = 0; i < order.size(); ++i)
        pos[order[i]] = i;
    int total = 0;
    for (int u : order) {
        for (int v : safe_get_neighbors(u)) {
            if (u < v) {
                int d = pos[u] - pos[v];
                total += d * d;
            }
        }
    }
    return total;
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
                                           steady_clock::time_point start_time,
                                           const vector<int>& node_degrees) {
    int k = connected_nodes.size();
    vector<int> unvisited(k), solution;
    iota(unvisited.begin(), unvisited.end(), 0);
    vector<bool> visited(k, false);

    int best = 0, max_deg = -1;
    for (int i = 0; i < k; ++i) {
        if (node_degrees[connected_nodes[i]] > max_deg) {
            max_deg = node_degrees[connected_nodes[i]];
            best = i;
        }
    }
    int current = best;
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
        for (int u : candidates) {
            int deg = node_degrees[connected_nodes[u]];
            scored.emplace_back(deg, u);
        }

        sort(scored.rbegin(), scored.rend());
        int max_score = scored.front().first;
        int min_score = scored.back().first;
        int threshold = max_score - ALPHA * (max_score - min_score);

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

pair<vector<int>, int> simulated_annealing(const vector<int>& indices,
                                           const vector<int>& connected_nodes,
                                           steady_clock::time_point start_time) {
    vector<int> order;
    unordered_map<int, int> pos;
    for (int idx : indices) {
        int node = connected_nodes[idx];
        order.push_back(node);
        pos[node] = order.size() - 1;
    }

    vector<int> best = order;
    int best_score = compute_objective(order);
    int current_score = best_score;

    double T = 1000.0;
    const double cooling_rate = 0.995;
    const double T_min = 1e-3;

    while (T > T_min && duration_cast<milliseconds>(steady_clock::now() - start_time).count() < TIME_LIMIT_MS - 500) {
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
            if (current_score < best_score) {
                best_score = current_score;
                best = order;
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

    vector<int> node_degrees(n);
    for (int u = 0; u < n; ++u)
        node_degrees[u] = safe_get_neighbors(u).size();
    int INT_MAX =  2147483647;

    int best_score = INT_MAX;
    vector<int> best_order;

    while (duration_cast<milliseconds>(steady_clock::now() - start_time).count() < TIME_LIMIT_MS - 1000) {
        auto indices = greedy_randomized_construction(connected_nodes, start_time, node_degrees);
        auto [improved, score] = simulated_annealing(indices, connected_nodes, start_time);

        if (score < best_score) {
            best_score = score;
            best_order = improved;
        }
    }

    shuffle(disconnected_nodes.begin(), disconnected_nodes.end(), default_random_engine(rand()));
    best_order.insert(best_order.end(), disconnected_nodes.begin(), disconnected_nodes.end());
    return {best_order, best_score};
}

int main(void)
{
    // The value for N is set in the grading system through an
    // environment variable, if present.    If not present, feel
    // welcome to set N to any value you want for local testing.
    N = 20;
    if (getenv("N") != NULL)
        N = atoi(getenv("N"));
    // cout << "Value of N is " << N << endl;

    // Below is the part of main() you should modify.
    // (you are welcome to write other functions above
    // and call them here, but all your code should be
    // submitted in this one file).
    // This code (which you should replace) just tries
    // random orderings (random permutations of 0..N-1)
    // until more than 4 seconds have elapsed, then
    // prints out whichever achieves the lowest objective
    // value.

    // NOTE: Please make sure to NOT change the amount
    // of time you should wait before printing - any
    // longer and you run the risk of your code timing
    // out for the testcase and not receiving credit.
    // auto start_time = chrono::high_resolution_clock::now();
    // vector<int> best_order, order;
    // long long int best_cost = -1;

    // while (true)
    // {
    //     order = vector<int>(N);
    //     for (int i = 0; i < N; i++)
    //     {
    //         order[i] = i;
    //         // start with initial order 0,1,2,3,...
    //         // then swap each element with a random preceding element
    //         // this makes the entire array a random permutaiton of 0...N-1
    //         swap(order[i], order[rand() % (i + 1)]);
    //     }
    //     long long int cost = squared_wire_length_objective(order);
    //     if (best_cost == -1 || cost < best_cost)
    //     {
    //         best_cost = cost;
    //         best_order = order; // remember best ordering so far...
    //     }

    //     // It's recommended to NOT make this call every single iteration -
    //     // this is a system call and is actually rather slow compared
    //     // to other commands. Instead, check every hundred iterations or so.
    //     // How often you check may need to be fine tuned in order to not time
    //     // out on the autograding system.
    //     //auto elapsed = (chrono::high_resolution_clock::now() - start_time) / 1.0e9;

    //     // Break out of the loop after 4 seconds
    //     // DO NOT increase the "4.0" - you risk your code timing out if you do
    //     //if (elapsed.count() > 4.0)
    //     //    break;
    // }
    // cout <<"Start" << endl;
    // int sd=1;

    // auto ret_val = _get_neighbors(0);
    // cout <<"Calling GRASP" << endl;

    auto [best_order, best_cost] = grasp(N);
    // cout << "finish" << endl;

    // At the end, you should print out a sequence of points
    // (a permutation of 0..N-1) delimited by whitespace
    for (int i = 0; i < N; i++)
        cout << best_order[i] << " ";
    cout << "\n";
}