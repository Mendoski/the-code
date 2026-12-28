#include <algorithm>
#include <iostream>
#include <limits>
#include <vector>

// Bounding function
int bound(const std::vector<std::vector<int>>& dist,
          const std::vector<int>& tour,
          const std::vector<bool>& visited) {
  int n = dist.size();
  int boundCost = 0;
  int lastCity = tour.back();
  
  // For each unvisited city, find minimum cost edge
  for (int i = 0; i < n; i++) {
    if (!visited[i]) {
      int minEdge = std::numeric_limits<int>::max();
      for (int j = 0; j < n; j++) {
        if (i != j) {
          minEdge = std::min(minEdge, dist[i][j]);
        }
      }
      boundCost += minEdge;
    }
  }
  
  return boundCost;
}

// recursive TSP solver
void solveTSP_rec(const std::vector<std::vector<int>>& dist,
                  std::vector<int>& tour,      // tour so far
                  std::vector<bool>& visited,  // visited cities (that belong to the tour so far)
                  int cost,                    // cost so far
                  int& minCost,                // best cost so far
                  std::vector<int>& bestTour)  // best tour so far
{
  int n = dist.size();
  int lastCity = tour.back();
  int numVisited = tour.size();

  // base case: all cities have been visited, add last edge to return to
  // starting city
  if (numVisited == n) {
    int totalCost = cost + dist[lastCity][0];
    if (totalCost < minCost) {
      minCost = totalCost;
      bestTour = tour;
      bestTour.push_back(0);  // return to starting city
    }
    return;
  }

  // Pruning logic
  int lowerBound = cost + bound(dist, tour, visited);
  if (lowerBound >= minCost) {
    return;
  }

  // try to visit all cities
  for (int i = 0; i < n; i++) {
    if (!visited[i]) {
      visited[i] = true;
      tour.push_back(i);
      solveTSP_rec(dist, tour, visited, cost + dist[lastCity][i], minCost,
                   bestTour);
      visited[i] = false;  // undo
      tour.pop_back();
    }
  }
}
std::vector<int> solveTSP(const std::vector<std::vector<int>>& dist) {
  int n = dist.size();
  int minCost = std::numeric_limits<int>::max();  // best so far = +infinity
  std::vector<int> bestTour;                      // best so far tour - empty
  std::vector<int> tour;                          // current tour - empty
  tour.push_back(0);                              // start from city 0
  std::vector<bool> visited(n, false);            // visited cities - all false
  visited[0] = true;                              // mark city 0 as visited
  solveTSP_rec(dist, tour, visited, 0, minCost, bestTour);
  return bestTour;
}

void run(const std::vector<std::vector<int>>& dist) {
  std::vector<int> solution = solveTSP(dist);
  int n = dist.size();
  // solution should include all cities and return to the start, so its size
  // should be number of cities + 1
  if (solution.size() != n + 1) {  // make sure the solution includes all cities
                                   // and returns to the start
    std::cerr << "Error: solution size does not match number of cities."
              << std::endl;
    return;
  }

  // calculate the total cost of the solution
  int cost = 0;
  for (int i = 0; i < n; ++i) {
    cost += dist[solution[i]][solution[i + 1]];
  }

  // reverse the order to make first visited city the smaller index:
  // if solution is 0,2,3,1,0 then reverse it to 0,1,3,2,0 (1 is smaller than 2)
  // Note that the two solutions are identical since distance matrix is
  // symmetric, so we are reversing in order to make it easier to compare with
  // other solutions.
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
  int cost = 0;
  std::vector<int> solution;
  std::vector<std::vector<int>> dist4 = {
      {0, 4, 2, 7},
      {4, 0, 8, 1},
      {2, 8, 0, 1},
      {7, 1, 1, 0},
  };
  run(dist4);

  ////////////////////////////////////////////////////////
  // 5 cities example
  std::vector<std::vector<int>> dist5 = {
      {0, 5, 3, 6, 9}, {5, 0, 3, 9, 7}, {3, 3, 0, 5, 6},
      {6, 9, 5, 0, 2}, {9, 7, 6, 2, 0},
  };
  // 0->2->1->4->3->0 is the optimal tour with cost 3+3+7+2+6 = 21
  run(dist5);
  // 6 cities example
  std::vector<std::vector<int>> dist6 = {
      {0, 6, 9, 1, 1, 7}, {6, 0, 6, 4, 1, 8}, {9, 6, 0, 1, 9, 5},
      {1, 4, 1, 0, 5, 7}, {1, 1, 9, 5, 0, 9}, {7, 8, 5, 7, 9, 0},
  };
  run(dist6);
  // 12 cities example
  std::vector<std::vector<int>> dist12 = {
      {0, 6, 8, 7, 1, 4, 4, 5, 1, 4, 4, 5},
      {6, 0, 5, 5, 7, 4, 3, 4, 9, 1, 9, 7},
      {8, 5, 0, 2, 8, 7, 7, 1, 1, 8, 8, 1},
      {7, 5, 2, 0, 2, 1, 3, 9, 4, 2, 5, 2},
      {1, 7, 8, 2, 0, 1, 8, 3, 6, 4, 9, 4},
      {4, 4, 7, 1, 1, 0, 9, 3, 5, 8, 4, 9},
      {4, 3, 7, 3, 8, 9, 0, 4, 6, 7, 6, 6},
      {5, 4, 1, 9, 3, 3, 4, 0, 1, 7, 8, 3},
      {1, 9, 1, 4, 6, 5, 6, 1, 0, 1, 4, 8},
      {4, 1, 8, 2, 4, 8, 7, 7, 1, 0, 7, 6},
      {4, 9, 8, 5, 9, 4, 6, 8, 4, 7, 0, 1},
      {5, 7, 1, 2, 4, 9, 6, 3, 8, 6, 1, 0},
  };
  run(dist12);
  // 13 cities example
  std::vector<std::vector<int>> dist13 = {
      {0, 7, 2, 6, 7, 6, 2, 1, 3, 1, 8, 9, 6},
      {7, 0, 3, 4, 7, 2, 9, 8, 6, 9, 3, 5, 8},
      {2, 3, 0, 6, 4, 5, 6, 8, 3, 5, 1, 3, 4},
      {6, 4, 6, 0, 8, 2, 7, 5, 9, 3, 8, 8, 7},
      {7, 7, 4, 8, 0, 8, 8, 6, 2, 8, 1, 7, 3},
      {6, 2, 5, 2, 8, 0, 6, 6, 5, 9, 5, 4, 8},
      {2, 9, 6, 7, 8, 6, 0, 2, 7, 3, 9, 8, 3},
      {1, 8, 8, 5, 6, 6, 2, 0, 5, 5, 7, 5, 5},
      {3, 6, 3, 9, 2, 5, 7, 5, 0, 3, 6, 9, 6},
      {1, 9, 5, 3, 8, 9, 3, 5, 3, 0, 4, 9, 1},
      {8, 3, 1, 8, 1, 5, 9, 7, 6, 4, 0, 6, 3},
      {9, 5, 3, 8, 7, 4, 8, 5, 9, 9, 6, 0, 2},
      {6, 8, 4, 7, 3, 8, 3, 5, 6, 1, 3, 2, 0},
  };
  run(dist13);
  // 14 cities example
  std::vector<std::vector<int>> dist14 = {
      {0, 1, 6, 6, 5, 2, 9, 1, 8, 1, 3, 9, 3, 5},
      {1, 0, 9, 5, 9, 6, 6, 8, 7, 8, 3, 5, 3, 6},
      {6, 9, 0, 7, 3, 3, 8, 9, 7, 6, 6, 5, 8, 2},
      {6, 5, 7, 0, 2, 9, 5, 1, 5, 1, 7, 2, 1, 7},
      {5, 9, 3, 2, 0, 6, 9, 5, 8, 4, 5, 4, 7, 9},
      {2, 6, 3, 9, 6, 0, 8, 9, 8, 7, 1, 7, 7, 6},
      {9, 6, 8, 5, 9, 8, 0, 2, 4, 1, 6, 9, 3, 9},
      {1, 8, 9, 1, 5, 9, 2, 0, 5, 2, 2, 7, 5, 8},
      {8, 7, 7, 5, 8, 8, 4, 5, 0, 9, 5, 9, 2, 6},
      {1, 8, 6, 1, 4, 7, 1, 2, 9, 0, 9, 7, 4, 7},
      {3, 3, 6, 7, 5, 1, 6, 2, 5, 9, 0, 4, 5, 3},
      {9, 5, 5, 2, 4, 7, 9, 7, 9, 7, 4, 0, 4, 5},
      {3, 3, 8, 1, 7, 7, 3, 5, 2, 4, 5, 4, 0, 5},
      {5, 6, 2, 7, 9, 6, 9, 8, 6, 7, 3, 5, 5, 0},
  };
  run(dist14);
}
