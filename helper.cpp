#include <vector>
#include <stdlib.h>
#include <stdexcept>
#include <iostream>

using namespace std;


vector<int> get_neighbors(int i) {
  
   throw std::runtime_error("Not Implemented yet");


}




// vector<int> bfs_degree_initial_order() {
//    vector<int> degree(N);
//    for (int i = 0; i < N; ++i)
//        degree[i] = neighbors[i].size();

//    int start = max_element(degree.begin(), degree.end()) - degree.begin();
//    vector<bool> visited(N, false);
//    vector<int> order;
//    priority_queue<pair<int, int>> q;

//    visited[start] = true;
//    q.push({degree[start], start});

//    while (!q.empty()) {
//        int curr = q.top().second;
//        q.pop();
//        order.push_back(curr);
//        for (int nbr : neighbors[curr]) {
//            if (!visited[nbr]) {
//                visited[nbr] = true;
//                q.push({degree[nbr], nbr});
//            }
//        }
//    }

//    for (int i = 0; i < N; ++i)
//        if (!visited[i])
//            order.push_back(i);

//    return order;
// }



// vector<int> spectral_initial_order(int max_iters = 100, double tol = 1e-6) {
//    vector<double> x(N, 1.0); // Initial guess (not orthogonal to eigenvectors)
//    vector<double> x_new(N, 0.0);
//    vector<double> degrees(N);
//    for (int i = 0; i < N; ++i)
//        degrees[i] = neighbors[i].size();

//    // Orthogonalize against trivial eigenvector (all 1s)
//    double mean = accumulate(x.begin(), x.end(), 0.0) / N;
//    for (int i = 0; i < N; ++i)
//        x[i] -= mean;

//    for (int iter = 0; iter < max_iters; ++iter) {
//        // x_new = L * x = D * x - A * x
//        fill(x_new.begin(), x_new.end(), 0.0);

//        for (int i = 0; i < N; ++i) {
//            x_new[i] += degrees[i] * x[i]; // D * x
//            for (int j : neighbors[i]) {
//                x_new[i] -= x[j]; // -A * x
//            }
//        }

//        // Normalize
//        double norm = sqrt(inner_product(x_new.begin(), x_new.end(), x_new.begin(), 0.0));
//        if (norm < 1e-10) break; // zero vector

//        for (int i = 0; i < N; ++i)
//            x_new[i] /= norm;

//        // Check for convergence
//        double dot = inner_product(x.begin(), x.end(), x_new.begin(), 0.0);
//        if (1.0 - abs(dot) < tol) break;

//        x.swap(x_new);
//    }

//    // Sort nodes by their Fiedler values
//    vector<pair<double, int>> ranked(N);
//    for (int i = 0; i < N; ++i)
//        ranked[i] = {x[i], i};

//    sort(ranked.begin(), ranked.end());

//    vector<int> order(N);
//    for (int i = 0; i < N; ++i)
//        order[i] = ranked[i].second;

//    return order;
// }