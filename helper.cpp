#include <vector>
#include <stdlib.h>

using namespace std;


vector<int> get_neighbors(int i) {
    int N=100;
    vector<int> answer;
    answer.push_back(i + 1 - (i % 2) * 2);
    for (int j = 0; j < N / 2; j++)
    {
        int nbr = i % 2 + j * 2;
        if (nbr != i && abs(nbr - i) < N / 2)
            answer.push_back(nbr);
    }
    return answer;


}