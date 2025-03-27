#include <vector>
#include <stdlib.h>
#include <stdexcept>
#include <iostream>

using namespace std;

int N;

vector<int> get_neighbors(int i) {
  
   throw std::runtime_error("Not Implemented yet");


}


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