#include <algorithm>  // std::sort
#include <iostream>   // std::cout, std::endl
#include <string>     // std::string
#include <vector>     // std::vector
// standard phone keypad mapping
// this is a suggestion - you can represent the mapping in any way you like
static const std::string mapping[10] = {
    "0",     // 0
    "1",     // 1
    "abc",   // 2
    "def",   // 3
    "ghi",   // 4
    "jkl",   // 5
    "mno",   // 6
    "pqrs",  // 7
    "tuv",   // 8
    "wxyz"   // 9
};
void phoneword_aux(const std::string& digits, std::size_t index, // current index in the digits string
                      std::string& current,
                      std::vector<std::string>& result) { 
  if (index == digits.size()) { // base case: if we've processed all digits
    result.push_back(current); // add the current combination to the result
    return;
  }

  const char digit = digits[index]; // get the current digit
  if (digit < '0' || digit > '9') { // check if the digit is valid
    return; 
  }

  for (char character : mapping[digit - '0']) { // iterate over the characters mapped to the current digit
    current.push_back(character); // add character to current combination
    phoneword_aux(digits, index + 1, current, result); // recursive call for next digit
    current.pop_back(); // backtrack to explore other combinations
  }
}
// any extra helper functions you need - for example phoneword_aux
std::vector<std::string> phoneword(
    const std::string& digits) {
  std::vector<std::string> result;
  std::string current;  // string to build the current combination
  phoneword_aux(digits, 0, current, result);
  return result;
}
int main() {
  std::vector<std::string> res = phoneword("3456");
  // sort for consistent output
  std::sort(res.begin(), res.end());
  std::cout << "Got " << res.size() << " words" << std::endl;
  for (auto const& s : res) {
    std::cout << s << std::endl;
  }
  res = phoneword("02103");
  std::sort(res.begin(), res.end());
  std::cout << "Got " << res.size() << " words" << std::endl;
  for (auto const& s : res) {
    std::cout << s << std::endl;
  }
}