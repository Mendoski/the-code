#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

void subset_rec(const std::string& elements,
                std::size_t index,
                std::string& current_subset,
                std::vector<std::string>& all_subsets) { // recursive function to generate all subsets
  if (index == elements.size()) { 
    all_subsets.push_back(current_subset); // base case: if we have considered all elements, add the current subset to the list of all subsets
    return;
  }
  current_subset.push_back(elements[index]); // Include the current element 
  subset_rec(elements, index + 1, current_subset, all_subsets); // Recur with the next index
  current_subset.pop_back(); // Exclude the current element and move to the next index
  subset_rec(elements, index + 1, current_subset, 
             all_subsets); // Recur with the next index 
}

std::vector<std::string> subsets(std::string const& elements) { // function to generate all subsets of a given set of elements
  std::vector<std::string> all_subsets; // vector to store all subsets
  std::string subset = ""; // string to store the current subset
  subset_rec(
      elements, 0, subset,
      all_subsets); // call the recursive function to generate all subsets  
  return all_subsets;
}

int main() {
  std::string elements = "abc";
  std::vector<std::string> all_subsets = subsets(elements);
  // for consistency we sort the subsets before printing them
  std::sort(all_subsets.begin(),
            all_subsets.end());  // sort the subsets in lexicographical order
  std::cout << "There are " << all_subsets.size() << " subsets of the set {"
            << elements << "}:" << std::endl;
  for (const auto& subset : all_subsets) {
    std::cout << "\"" << subset << "\"" << std::endl;
  }
  elements = "12345";
  all_subsets = subsets(elements);
  // for consistency we sort the subsets before printing them
  std::sort(all_subsets.begin(),
            all_subsets.end());  // sort the subsets in lexicographical order
  std::cout << "There are " << all_subsets.size() << " subsets of the set {"
            << elements << "}:" << std::endl;
  for (const auto& subset : all_subsets) {
    std::cout << "\"" << subset << "\"" << std::endl;
  }
  return 0;
}