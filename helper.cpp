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
