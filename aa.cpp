// #include <bits/stdc++.h>
// using namespace std;
// using namespace std::chrono;

// const double ALPHA = 0.3;
// const int SAMPLE_SIZE = 100;
// const int MAX_LOCAL_ITERS = 2000;
// const int TIME_LIMIT_MS = 4800;  // ~4.8s to stay safe

// int n;
// unordered_map<int, vector<int>> neighbor_cache;

// vector<int> get_neighbors(int i);

// vector<int> _get_neighbors(int i) {
//     char * local = getenv("LOCAL");

//     if (local != NULL) {
        
//        return  get_neighbors_local(i)

//     }
//     else {
//         return get_neighbors(i)

//     }

// }

// vector<int> safe_get_neighbors(int u) {
//     if (neighbor_cache.find(u) == neighbor_cache.end()) {
//         neighbor_cache[u] = get_neighbors(u);
//     }
//     return neighbor_cache[u];
// }

// int compute_objective(const vector<int>& order) {
//     unordered_map<int, int> pos;
//     for (int i = 0; i < order.size(); ++i) {
//         pos[order[i]] = i;
//     }

//     int total = 0;
//     for (int u : order) {
//         for (int v : safe_get_neighbors(u)) {
//             if (u < v) {
//                 int d = pos[u] - pos[v];
//                 total += d * d;
//             }
//         }
//     }
//     return total;
// }

// int incremental_change(const unordered_map<int, int>& pos, int u, int v) {
//     int delta = 0;
//     int i = pos.at(u), j = pos.at(v);
//     for (int neighbor : safe_get_neighbors(u)) {
//         if (neighbor == v) continue;
//         int k = pos.at(neighbor);
//         delta += (j - k) * (j - k) - (i - k) * (i - k);
//     }
//     for (int neighbor : safe_get_neighbors(v)) {
//         if (neighbor == u) continue;
//         int k = pos.at(neighbor);
//         delta += (i - k) * (i - k) - (j - k) * (j - k);
//     }
//     return delta;
// }

// vector<int> greedy_randomized_construction(
//     const vector<int>& connected_nodes,
//     steady_clock::time_point start_time)
// {
//     unordered_set<int> unvisited;
//     int k = connected_nodes.size();
//     for (int i = 0; i < k; ++i) unvisited.insert(i);

//     vector<int> solution;
//     int current = rand() % k;
//     solution.push_back(current);
//     unvisited.erase(current);

//     while (!unvisited.empty()) {
//         auto now = steady_clock::now();
//         if (duration_cast<milliseconds>(now - start_time).count() > TIME_LIMIT_MS - 1000) {
//             // Fill remaining randomly
//             vector<int> rest(unvisited.begin(), unvisited.end());
//             shuffle(rest.begin(), rest.end(), default_random_engine(rand()));
//             solution.insert(solution.end(), rest.begin(), rest.end());
//             return solution;
//         }

//         vector<int> candidates;
//         if (unvisited.size() <= SAMPLE_SIZE) {
//             candidates.assign(unvisited.begin(), unvisited.end());
//         } else {
//             sample(unvisited.begin(), unvisited.end(), back_inserter(candidates),
//                    SAMPLE_SIZE, mt19937{random_device{}()});
//         }

//         vector<pair<int, int>> scored;
//         for (int u : candidates) {
//             int count = 0;
//             int node_u = connected_nodes[u];
//             for (int placed : solution) {
//                 if (find(safe_get_neighbors(node_u).begin(), safe_get_neighbors(node_u).end(),
//                          connected_nodes[placed]) != safe_get_neighbors(node_u).end()) {
//                     count++;
//                 }
//             }
//             scored.emplace_back(count, u);
//         }

//         sort(scored.rbegin(), scored.rend());
//         int max_score = scored.front().first;
//         int min_score = scored.back().first;
//         int threshold = max_score - ALPHA * (max_score - min_score);

//         vector<int> rcl;
//         for (auto& [score, idx] : scored) {
//             if (score >= threshold) rcl.push_back(idx);
//         }

//         int chosen = rcl[rand() % rcl.size()];
//         solution.push_back(chosen);
//         unvisited.erase(chosen);
//     }

//     return solution;
// }

// pair<vector<int>, int> local_search(
//     vector<int>& order_indices,
//     const vector<int>& connected_nodes,
//     steady_clock::time_point start_time)
// {
//     vector<int> order;
//     unordered_map<int, int> pos;
//     for (int i = 0; i < order_indices.size(); ++i) {
//         int node = connected_nodes[order_indices[i]];
//         order.push_back(node);
//         pos[node] = i;
//     }

//     int best_score = compute_objective(order);
//     vector<int> best_order = order;

//     for (int iter = 0; iter < MAX_LOCAL_ITERS; ++iter) {
//         auto now = steady_clock::now();
//         if (duration_cast<milliseconds>(now - start_time).count() > TIME_LIMIT_MS - 500)
//             break;

//         int i = rand() % order.size();
//         int j = rand() % order.size();
//         if (i == j) continue;
//         if (i > j) swap(i, j);
//         int u = best_order[i], v = best_order[j];

//         int delta = incremental_change(pos, u, v);
//         if (delta < 0) {
//             swap(best_order[i], best_order[j]);
//             swap(pos[u], pos[v]);
//             best_score += delta;
//         }
//     }

//     return {best_order, best_score};
// }

// pair<vector<int>, int> grasp(int n_input) {
//     n = n_input;
//     steady_clock::time_point start_time = steady_clock::now();

//     // Partition into connected and disconnected nodes
//     vector<int> connected_nodes, disconnected_nodes;
//     for (int u = 0; u < n; ++u) {
//         auto nbrs = safe_get_neighbors(u);
//         if (nbrs.empty()) disconnected_nodes.push_back(u);
//         else connected_nodes.push_back(u);
//     }

//     int best_score = INT_MAX;
//     vector<int> best_order;

//     while (duration_cast<milliseconds>(steady_clock::now() - start_time).count() < TIME_LIMIT_MS - 1000) {
//         auto candidate_indices = greedy_randomized_construction(connected_nodes, start_time);

//         auto [improved_order, score] =
//             local_search(candidate_indices, connected_nodes, start_time);

//         if (score < best_score) {
//             best_score = score;
//             best_order = improved_order;
//         }
//     }

//     // Shuffle and append disconnected nodes
//     shuffle(disconnected_nodes.begin(), disconnected_nodes.end(), default_random_engine(rand()));
//     best_order.insert(best_order.end(), disconnected_nodes.begin(), disconnected_nodes.end());

//     return {best_order, best_score};
// }

// int main() {
//     srand(time(0));

//     // You must define `n` and provide `get_neighbors(int u)`
//     int n = 10000; // or whatever is given
//     auto [solution, score] = grasp(n);

//     cout << "Objective: " << score << "\n";
//     cout << "Order: ";
//     for (int node : solution) cout << node << " ";
//     cout << "\n";

//     return 0;
// }
