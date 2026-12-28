#include <iostream>
#include <vector>
#include <algorithm>
#include <limits>

std::vector<int> solveTSP(std::vector<std::vector<int>> const& dist) {
    const int n = static_cast<int>(dist.size());
    if (n == 0) {
        return {};
    }

    std::vector<int> tour(n);
    for (int city = 0; city < n; ++city) {
        tour[city] = city;
    }

    std::vector<int> bestTour;
    long long bestCost = std::numeric_limits<long long>::max();
    do {
        long long cost = 0;
        for (int i = 0; i < n; ++i) {
            cost += dist[tour[i]][tour[(i + 1) % n]];
        }

        if (cost < bestCost) {
            bestCost = cost;
            bestTour = tour;
            bestTour.push_back(0);
        }
    } while (std::next_permutation(tour.begin() + 1, tour.end()));

    return bestTour;
}
void run( const std::vector<std::vector<int>>& dist) {
std::vector<int> solution = solveTSP(dist);
int n = dist.size();
// solution should include all cities and return to the start, so its size should be number of cities + 1
if ( solution.size() != n+1 ) { // make sure the solution includes all cities and returns to the start
std::cerr << "Error: solution size does not match number of cities." << std
::endl;
return;
}
// calculate the total cost of the solution
int cost = 0;
for (int i = 0; i < n; ++i) {
cost += dist[solution[i]][solution[i + 1]];
}
// reverse the order to make first visited city the smaller index:
// if solution is 0,2,3,1,0 then reverse it to 0,1,3,2,0 (1 is smaller than 2)
// Note that the two solutions are identical since distance matrix is symmetric,
// so we are reversing in order to make it easier to compare with other solutions.
if (solution[1] > solution[solution.size() - 2]) {
std::reverse(solution.begin() + 1, solution.end() - 1);
}
std::cout << "Minimum cost: " << cost << std::endl;
std::cout << "Best tour: ";
for (int city : solution) {
std::cout << city << " ";
}
std::cout << std::endl;
}
int main() {
std::vector<std::vector<int>> dist4 = {
{ 0, 4, 2, 7 },
{ 4, 0, 8, 1 },
{ 2, 8, 0, 1 },
{ 7, 1, 1, 0 },
};
run(dist4);
/////////////////////////////////////////////////////////
// 5 cities example
std::vector<std::vector<int>> dist5 = {
{ 0, 5, 3, 6, 9 },
{ 5, 0, 3, 9, 7 },
{ 3, 3, 0, 5, 6 },
{ 6, 9, 5, 0, 2 },
{ 9, 7, 6, 2, 0 },
};
// 0->2->1->4->3->0 is the optimal tour with cost 3+3+7+2+6 = 21
run(dist5);
// 6 cities example
std::vector<std::vector<int>> dist6 = {
{0, 6, 9, 1, 1, 7},
{6, 0, 6, 4, 1, 8},
{9, 6, 0, 1, 9, 5},
{1, 4, 1, 0, 5, 7},
{1, 1, 9, 5, 0, 9},
{7, 8, 5, 7, 9, 0},
};
run(dist6);
}