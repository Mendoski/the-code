#include <iostream>
#include <map>
// do not modify struct and 2 print and 2 get functions below
struct Bimap {
  std::map<int, std::string> myMap_kv;
  std::map<std::string, int> myMap_vk;
};
void print_kv(Bimap const& bimap) {
  std::cout << "Key-Value pairs:\n";
  for (const auto& pair : bimap.myMap_kv) {
    std::cout << pair.first << " -> " << pair.second << "\n";
  }
}
void print_vk(Bimap const& bimap) {
  std::cout << "Value-Key pairs:\n";
  for (const auto& pair : bimap.myMap_vk) {
    std::cout << pair.first << " -> " << pair.second << "\n";
  }
}
std::string const* get_value(Bimap const& bimap, int key) {
  std::map<int, std::string>::const_iterator it = bimap.myMap_kv.find(key);
  if (it != bimap.myMap_kv.end()) {
    return &(it->second);
  }
  // else
  return nullptr;
}
int const* get_key(Bimap const& bimap, std::string const& value) {
  std::map<std::string, int>::const_iterator it = bimap.myMap_vk.find(value);
  if (it != bimap.myMap_vk.end()) {
    return &(it->second);
  }
  // else
  return nullptr;
}
// modify functions below
void insert(Bimap& bimap, int key, std::string const& value) {
  // use find to check if key or value already exists
  // index operator will insert if key or value does not exist, which we don’t want
  std::map<int, std::string>::iterator key_it = bimap.myMap_kv.find(key);
  std::map<std::string, int>::iterator value_it = bimap.myMap_vk.find(value);
  bool key_exists = (key_it != bimap.myMap_kv.end());
  bool value_exists = (value_it != bimap.myMap_vk.end());
  // be careful to check from most specific to least specific case,
  // for example - moving case 2 below 3 or 4 will make case 2 unreachable
  // Case 1: if exactly (key, value) pair exists, do nothing - code provided
  if (key_exists && value_exists && key_it->second == value) {
    return;
  }
  // Case 2: if both exist, but corresponding value and key are different:
  // i.e. myMap_kv has (key, value1) and (key2, value)
  // and myMap_vk has (value1, key) and (value, key2)
  // 1) delete (key2, value) and (value1, key)
  // 2) change (key, value1) to (key, value) and (value, key2) to (value, key)
  if (key_exists && value_exists) {
    bimap.myMap_kv.erase(value_it->second);
    bimap.myMap_vk.erase(key_it->second);
    key_it->second = value;
    value_it->second = key;
    return;
  }
  // Case 3: if key exists but value is different
  // i.e. (key, value1) exists but we want to insert (key, value)
  if (key_exists) {
    bimap.myMap_vk.erase(key_it->second);
    key_it->second = value;
    bimap.myMap_vk[value] = key;
    return;
  }
  // Case 4: if value exists but key is different
  // i.e. (key1, value) exists but we want to insert (key, value)
  if (value_exists) {
    bimap.myMap_kv.erase(value_it->second);
    value_it->second = key;
    bimap.myMap_kv[key] = value;
    return;
  }
  // Case 5: if neither exists, simply insert into both maps - code provided
  bimap.myMap_kv[key] = value;
  bimap.myMap_vk[value] = key;
}
unsigned int size(Bimap const& bimap) {
  return static_cast<unsigned int>(bimap.myMap_kv.size());
}
void clear(Bimap& bimap) {
  bimap.myMap_kv.clear();
  bimap.myMap_vk.clear();
}
void remove_by_key(Bimap& bimap, int key) {
  std::map<int, std::string>::iterator key_it = bimap.myMap_kv.find(key);
  if (key_it == bimap.myMap_kv.end()) {
    return;
  }
  bimap.myMap_vk.erase(key_it->second);
  bimap.myMap_kv.erase(key_it);
}
void remove_by_value(Bimap& bimap, std::string const& value) {
  std::map<std::string, int>::iterator value_it = bimap.myMap_vk.find(value);
  if (value_it == bimap.myMap_vk.end()) {
    return;
  }
  bimap.myMap_kv.erase(value_it->second);
  bimap.myMap_vk.erase(value_it);
}
// insert - no duplicates - case 5
void test0() {
  Bimap bimap;
  insert(bimap, 1, "one");
  insert(bimap, 2, "two");
  insert(bimap, 3, "three");
  print_kv(bimap);
  print_vk(bimap);
}
// insert - duplicate key - case 3
void test1() {
  Bimap bimap;
  insert(bimap, 1, "one");
  insert(bimap, 2, "two");
  insert(bimap, 3, "three");
  insert(bimap, 2, "TWO");  // should overwrite (2, "two") with (2, "TWO")
  print_kv(bimap);
  print_vk(bimap);
}
// insert - duplicate value - case 4
void test2() {
  Bimap bimap;
  insert(bimap, 1, "one");
  insert(bimap, 2, "two");
  insert(bimap, 3, "three");
  insert(bimap, 22, "two");  // should overwrite (2, "two") with (22, "two")
  print_kv(bimap);
  print_vk(bimap);
}
// insert - both key and value exist but in different pairs - case 2
void test3() {
  Bimap bimap;
  insert(bimap, 1, "one");
  insert(bimap, 2, "two");
  insert(bimap, 3, "three");
  insert(
      bimap, 2,
      "three");  // should "merge" (2, "two") and (3, "three") to (2, "three")
  print_kv(bimap);
  print_vk(bimap);
}
// insert - (key,value) pair already exists - case 1
void test4() {
  Bimap bimap;
  insert(bimap, 1, "one");
  insert(bimap, 2, "two");
  insert(bimap, 3, "three");
  insert(bimap, 2, "two");    // should do nothing
  insert(bimap, 3, "three");  // should do nothing
  print_kv(bimap);
  print_vk(bimap);
}
// test removal of key and value
void test5() {
  Bimap bimap;
  insert(bimap, 1, "one");
  insert(bimap, 2, "two");
  insert(bimap, 3, "three");
  print_kv(bimap);
  print_vk(bimap);
  remove_by_key(bimap, 2);
  remove_by_key(bimap, 3);
  remove_by_key(bimap, 11);  // does nothing
  remove_by_value(bimap, "one");
  remove_by_value(bimap, "eleven");  // does nothing
  print_kv(bimap);
  print_vk(bimap);
}
// test size and clear
void test6() {
  Bimap bimap;
  insert(bimap, 1, "one");
  insert(bimap, 2, "two");
  insert(bimap, 3, "three");
  std::cout << "Size: " << size(bimap) << "\n";
  clear(bimap);
  std::cout << "Size: " << size(bimap) << "\n";
}
// test get_value and get_key - both function are provided
void test7() {
  Bimap bimap;
  insert(bimap, 1, "one");
  insert(bimap, 2, "two");
  insert(bimap, 3, "three");
  auto p_value = get_value(bimap, 2);
  if (p_value) {
    std::cout << "Value for key 2: " << *p_value << "\n";
  } else {
    std::cout << "Key 2 not found\n";
  }
  auto p_key = get_key(bimap, "three");
  if (p_key) {
    std::cout << "Key for value ’three’: " << *p_key << "\n";
  } else {
    std::cout << "Value ’three’ not found\n";
  }
  auto p_key_not_found = get_key(bimap, "four");
  if (p_key_not_found) {
    std::cout << "Key for value ’four’: " << *p_key_not_found << "\n";
  } else {
    std::cout << "Value ’four’ not found\n";
  }
}
int main() {
  std::cout << "Running test0...\n";
  test0();
  std::cout << "Running test1...\n";
  test1();
  std::cout << "Running test2...\n";
  test2();
  std::cout << "Running test3...\n";
  test3();
  std::cout << "Running test4...\n";
  test4();
  std::cout << "Running test5...\n";
  test5();
  std::cout << "Running test6...\n";
  test6();
  std::cout << "Running test7...\n";
  test7();
}