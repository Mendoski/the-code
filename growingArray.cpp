#include <chrono>
#include <iostream>

// do not modify the provided code
struct GrowingArray {
  int *data;
  int capacity;
  int size;
};
void initArray(GrowingArray &arr) {
  arr.capacity = 1;
  arr.size = 0;
  arr.data = new int[arr.capacity];
}
void pushBack(GrowingArray &arr, int value) {
  if (arr.size == arr.capacity) {
    arr.capacity *= 2;
    int *newData = new int[arr.capacity];
    for (int i = 0; i < arr.size; i++) {
      newData[i] = arr.data[i];
    }
    delete[] arr.data;
    arr.data = newData;
  }
  arr.data[arr.size] = value;
  ++arr.size;
}
// note that popBack just marks a slot as unused
void popBack(GrowingArray &arr) {
  if (arr.size > 0) {
    --arr.size;
  }
}
void printArray(GrowingArray const &arr) {
  std::cout << "Array capacity: " << arr.capacity << ", size: " << arr.size
            << ", elements: ";
  for (int i = 0; i < arr.size; ++i) {
    std::cout << arr.data[i] << " ";
  }
  std::cout << std::endl;
}
void freeArray(GrowingArray &arr) {
  delete[] arr.data;
  arr.data = nullptr;
  arr.capacity = 0;
  arr.size = 0;
}
// your code
// insert at any position
void insertAt(GrowingArray &arr, int index, int value) {
  if (index < 0 || index > arr.size) {
    return;
  }
  // if the array is full, double its capacity
  if (arr.size == arr.capacity) {
    arr.capacity *= 2;
    int *newData = new int[arr.capacity];
    for (int i = 0; i < arr.size; i++) {
      newData[i] = arr.data[i];
    }
    // free the old array and update the pointer
    delete[] arr.data;
    arr.data = newData;
  }
  // shift elements to the right to make space for the new element
  for (int i = arr.size; i > index; i--) {
    arr.data[i] = arr.data[i - 1];
  }
  // insert the new element at the specified index
  arr.data[index] = value;
  ++arr.size;
}
// delete at any position
// note that deleteAt just marks a slot as unused
void deleteAt(GrowingArray &arr, int index) {
  if (index < 0 || index >= arr.size) {
    return;
  }
  // shift elements to the left to fill the gap created by the deleted element
  for (int i = index; i < arr.size - 1; i++) {
    arr.data[i] = arr.data[i + 1];
  }
  // mark the last slot as unused
  --arr.size;
}
int main() {
  // do not modify code related to array "arr"
  GrowingArray arr;
  initArray(arr);
  pushBack(arr, 1);
  pushBack(arr, 2);
  pushBack(arr, 3);
  pushBack(arr, 4);
  pushBack(arr, 5);
  printArray(arr);
  popBack(arr);
  popBack(arr);
  printArray(arr);
  insertAt(arr, 0, -1);
  insertAt(arr, 0, -2);
  insertAt(arr, 0, -3);
  insertAt(arr, 2, 10);
  insertAt(arr, 2, 20);
  insertAt(arr, 3, 30);
  printArray(arr);
  deleteAt(arr, 0);
  deleteAt(arr, 2);
  deleteAt(arr, 4);
  printArray(arr);
  freeArray(arr);  // to avoid memory leak
  // you may modify code below
  // sample code to analyze the time it takes to insert in tha back
  int sizes_pushBack[] = {
      10000000,
      20000000,
      40000000,
      80000000,
  };  // each next size is 2 times bigger than the previous one
  // recommended array sizes for insert in the front:
  int sizes_insert_front[] = {10000, 20000, 40000, 80000, 160000, 320000};
  // each next size is 2 times bigger than the previous one
  std::chrono::duration<double, std::milli> previous_duration =
      std::chrono::milliseconds(0);
  // time insert in front and pushBack
  for (int size : sizes_pushBack) {
    std::cout << "Size: " << size << ", ";
    GrowingArray arr2;
    initArray(arr2);
    std::chrono::steady_clock::time_point start =
        std::chrono::steady_clock::now();
    for (int i = 0; i < size; ++i) {
      pushBack(arr2, i);
    }
    std::chrono::steady_clock::time_point end =
        std::chrono::steady_clock::now();
    std::chrono::duration<double, std::milli> duration = end - start;
    std::cout << "pushBack time: " << duration.count() << " ms";
    if (previous_duration > std::chrono::milliseconds(0)) {
      std::cout << ", ratio: "
                << (double)duration.count() / previous_duration.count();
    }
    std::cout << std::endl;
    previous_duration = duration;
    freeArray(arr2);
  }
  // Part 2: benchmark building an array by inserting at the front.
  for (int size : sizes_insert_front) {
    std::cout << "Size: " << size << ", ";
    GrowingArray arr3;
    initArray(arr3);
    std::chrono::steady_clock::time_point start =
        std::chrono::steady_clock::now();
    for (int i = 0; i < size; ++i) {
      insertAt(arr3, 0, i);
    }
    std::chrono::steady_clock::time_point end =
        std::chrono::steady_clock::now();
    std::chrono::duration<double, std::milli> duration = end - start;
    std::cout << "insertAt (Front) time: " << duration.count() << " ms";
    if (previous_duration > std::chrono::milliseconds(0)) {
      std::cout << ", ratio: "
                << (double)duration.count() / previous_duration.count();
    }
    std::cout << std::endl;
    previous_duration = duration;
    freeArray(arr3);
  }
}
// analysis of pushBack:
// Here is output of the above code for pushBack:
// Size: 10000000, pushBack time: 68.2837 ms
// Size: 20000000, pushBack time: 127.616 ms, ratio: 1.86891
// Size: 40000000, pushBack time: 255.767 ms, ratio: 2.00419
// Size: 80000000, pushBack time: 498.945 ms, ratio: 1.95078
// as we can see increasing the size of the array by 2 times increases the time
// taken to pushBack by about 2 times. This is expected because pushBack has an
// amortized time complexity of O(1), but when the array needs to be resized. So
// adding n elements in the back is O(n) time, thus doubling the size of the
// array doubles the time taken to pushBack n elements. Thus we can predict that
// inserting 320000000 elements will take linearly more time than inserting
// 80000000 elements, so we can estimate the time taken to insert 320000000
// elements as follows:
// - 320000000 / 80000000 = 4 times larger array
// - 498.945 * 4 ms = 1995.78 ms - about 2 seconds

// analysis of insertAt (Front):
// Here is output of the above code for insertAt (Front):
// Size: 10000, insertAt (Front) time: 38.1313 ms, ratio: 0.119787
// Size: 20000, insertAt (Front) time: 138.215 ms, ratio: 3.62471
// Size: 40000, insertAt (Front) time: 649.685 ms, ratio: 4.70055
// Size: 80000, insertAt (Front) time: 2315.89 ms, ratio: 3.56463
// Size: 160000, insertAt (Front) time: 8741.48 ms, ratio: 3.77457
// Size: 320000, insertAt (Front) time: 36557.7 ms, ratio: 4.18209
// as we can see increasing the size of the array by 2 times increases the time
// taken to insertAt (Front) by about 4 times. This is expected because insertAt(Front) 
// has a time complexity of O(n), because we need to shift all the
// elements to the right to make space for the new element. So adding n elements
// at the front is O(n^2) time, thus doubling the size of the array quadruples
// the time taken to insertAt (Front) n elements. Thus we can predict that
// building an 80,000,000-element array this way would take approximately:
// 80,000,000 / 320,000 = 250 times as many elements
// 250^2 = 62,500 times longer
// 36,557.7 ms * 62,500 = 2,285,000,000 ms = 2,285,000 seconds = 38,083 minutes
// 634 hours = 26.4 days
// We can see that building an array by inserting at the front is inefficient 
// and should be avoided for large sized arrays.