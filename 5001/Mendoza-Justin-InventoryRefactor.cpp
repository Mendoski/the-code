#include <cassert>
#include <cmath>
#include <print>
#include <string>
#include <vector>

struct Item {
  std::string name;
  int quantity;
  float weight;
};

const int kEncumbranceLimit = 50;

// Checks if an item has valid data: non-negative quantity and weight, and finite weight.
constexpr bool IsValidItem(const Item& item) noexcept {
  return item.quantity >= 0 && item.weight >= 0.0f &&
         std::isfinite(item.weight);
}

bool IsEncumbered(const std::vector<Item>& inventory) {
  float totalWeight = 0.0f;
  for (const auto& item : inventory) {
    // Treat valid item data as an inventory invariant while developing.
    assert(IsValidItem(item));
    totalWeight += item.weight * static_cast<float>(item.quantity);
  }
  return totalWeight > kEncumbranceLimit;
}

// Finds an item in the inventory by name. Returns an iterator to the item if found, or inventory.end() if not found.
auto FindItem(const std::vector<Item>& inventory,
              const std::string& name) noexcept {
  return std::ranges::find_if(
      inventory, [&name](const Item& item) { return item.name == name; });
}

// Overload of FindItem for non-const inventory, allowing modification of the found item.
auto FindItem(std::vector<Item>& inventory, const std::string& name) noexcept {
  return std::ranges::find_if(
      inventory, [&name](const Item& item) { return item.name == name; });
}

void RemoveItem(std::vector<Item>& inventory, const std::string& target) {
  const auto it = FindItem(inventory, target);
  if (it != inventory.end()) {
    // Remove one unit from a stack; erase the entry when its last unit is removed.
    if (it->quantity > 1) {
      it->quantity--;
    } else {
      inventory.erase(it);
    }
  }
}

// A set of automated tests to verify the inventory management functions.
void RunAutomatedTests() {
  std::vector<Item> testInventory{{"Sword", 1, 55.0f}, {"Shield", 1, 20.0f}};
  assert(IsEncumbered(testInventory) == true);

  RemoveItem(testInventory, "Shield");
  assert(testInventory.size() == 1);
  assert(FindItem(testInventory, "Shield") == testInventory.end());

  RemoveItem(testInventory, "Sword");
  assert(testInventory.empty());
}

int main() {
  std::vector<Item> inventory = {{"Sword", 1, 15.0f},
                                 {"Shield", 1, 20.0f},
                                 {"Dagger", 2, 3.0f},
                                 {"Potion", 4, 0.5f}};

  std::string item{"Dagger"};
  const auto it = FindItem(inventory, item);
  if (it != inventory.end()) {
    const auto index = std::distance(inventory.begin(), it);
    std::println("Found {} at index: {}", item, index);
  } else {
    std::println("{} not found in inventory", item);
  }

  RunAutomatedTests();

  return 0;
}