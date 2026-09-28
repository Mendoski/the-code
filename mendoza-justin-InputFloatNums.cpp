#include <algorithm>  // fold_left
#include <functional> // plus
#include <iostream>   // cin
#include <iterator>   // istream_iterator
#include <print>    
#include <ranges>
#include <vector>

int main()
{
  std::println("Input some numbers. Press Ctrl+D when done.");

  //Swapped iterator type from int to double for floating-point input
  using input = std::istream_iterator<double>;
  const std::vector<double> numbers(input{std::cin}, input{});

  //Calculate the sum and product of the input numbers using 0.0 and 1.0
  const double sum = std::ranges::fold_left(numbers, 0.0, std::plus{});
  const double product = std::ranges::fold_left(numbers, 1.0, std::multiplies{});

  //Formatted output to two decimal places for floating-point numbers
  std::println("\nCount : {}", std::size(numbers));
  std::println("Sum : {:.2f}", sum);
  std::println("Product : {:.2f}", product);

  return EXIT_SUCCESS;
}