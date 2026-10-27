#include <iostream>
#include <vector>
// ---------------------------------------------------------------------
// Provided MAX-heap implementation - compared to code provided in notes
// all comparison of elements are reversed
// ---------------------------------------------------------------------
int parent(int i) { return (i - 1) / 2; }  // integer division truncates toward 0, which is correct here 
int left(int i) { return 2 * i + 1; }
int right(int i) { return 2 * i + 2; }
int top(std::vector<int> const& heap) { return heap[0]; 
}

// i is the index of the node to bubble up
void bubbleUp(std::vector<int>& heap, int i) {
  while (i > 0 && heap[i] > heap[parent(i)]) {
    std::swap(heap[i], heap[parent(i)]);
    i = parent(i);
  }
}
void push(std::vector<int>& heap, int value) {
  heap.push_back(value);  // append in the end of the vector - the next available position 
  bubbleUp(heap, heap.size() - 1);
}

void heapify(std::vector<int>& heap, int i) {
  int n = heap.size();
  while (true) {
    int largest = i;
    if (left(i) < n && heap[left(i)] > heap[largest]) largest = left(i);
    if (right(i) < n && heap[right(i)] > heap[largest]) largest = right(i);
    if (largest == i) break;
    std::swap(heap[i], heap[largest]);
    i = largest;
  }
}

void pop(std::vector<int>& heap) {
  heap[0] = heap.back();  // move last element to the root
  heap.pop_back();        // remove the (now duplicated) last element
  if (!heap.empty()) heapify(heap, 0);
}

// ---------------------------------------------------------------------
// Solution
// ---------------------------------------------------------------------
// Turn an arbitrary vector into a valid max-heap, in place, in O(n).
// Every index >= n/2 is a leaf (trivially a valid heap of size 1), so we
// only need to fix internal nodes, from the last one back to the root -
// by the time heapify(heap, i) runs, both of i’s subtrees are already
// valid heaps, which is exactly what heapify() assumes.

void buildHeap(std::vector<int>& heap) {
  int n = heap.size();
  for (int i = n / 2 -1; i >= 0; --i) {
    heapify(heap, i);
  }
}

// Same logic as heapify(), but the heap is NOT THE WHOLE vector -
// only the prefix heap[0..heapSize-1] -
// indices >= heapSize are off limits (they hold already-sorted output).

void trickleDown(std::vector<int>& heap, int i, int heapSize) {
  if (i >= heapSize) return;
  while (true) {
    int maxIndex = i;
    if (left(i) < heapSize && heap[left(i)] > heap[maxIndex]) maxIndex = left(i);
    if (right(i) < heapSize && heap[right(i)] > heap[maxIndex]) maxIndex = right(i);
    if (maxIndex == i) break;
    std::swap(heap[i], heap[maxIndex]);
    i = maxIndex;
  }
}

// Sort arr in increasing order
//
// Phase 1: build a max-heap out of the whole array - O(n).
// Phase 2: repeatedly swap the root (the current maximum) with the last
// element of the still-active heap, then shrink the heap by one and
// sift the new root back down. Each extracted maximum lands one position
// further from the front than the previous one, so the smallest overall
// value ends up last, the second smallest ends up second-to-last, and so
// on - i.e. the array ends up sorted

void heapSort(std::vector<int>& arr) {
    buildHeap(arr);
    int heapSize = arr.size();
    if (heapSize <= 1) return;
    while (heapSize > 1) {
        std::swap(arr[0], arr[heapSize - 1]);
        --heapSize;
        trickleDown(arr, 0, heapSize);
    }
}

// ---------------------------------------------------------------------
// Test harness.
// ---------------------------------------------------------------------

void printVector(const std::vector<int>& v) {
  for (int x : v) std::cout << x << " ";
  std::cout << std::endl;
}

void run(std::vector<int> arr) {  // note: passed by value, so the caller’s copy is untouched 
  std::cout << "Before: ";
  printVector(arr);
  heapSort(arr);  // passed by reference, so the caller’s copy is modified
  std::cout << "After: ";
  printVector(arr);
  std::cout << std::endl;
}

int main() {
  run({2, 1});
  run({2, 3, 1});
  run({4, 2, 3, 1});
  run({4, 10, 3, 5, 1, 8});
  run({1, 2, 3, 4, 5, 6, 7, 8, 9, 10});
  run({9, 8, 7, 6, 5, 4, 3, 2, 1});
  run({3, 3, 1, 2, 3, 2, 1});
  run({-5, 10, 0, -3, 7, 2});
  run({7, 2, 14, 9, 0, 5, 11, 3, 8, 1, 13, 6, 10, 4, 12});
}