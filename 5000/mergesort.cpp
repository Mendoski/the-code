#include <iostream>
#include <ostream>
#include <vector>
using std::vector;
class IntCounting {
 public:
  IntCounting(int i = 0) : value(i) {}
  IntCounting(IntCounting const& other) : value(other.value) {
    ++count;  // increment count on each assignment
  }
  IntCounting& operator=(IntCounting const& other) {
    value = other.value;
    ++count;  // increment count on each assignment
    return *this;
  }
  bool operator<(IntCounting const& other) const { return value < other.value; }
  bool operator>(IntCounting const& other) const {
    return other < *this;  // reuse operator<
  }
  // stream insert operator for printing
  friend std::ostream& operator<<(std::ostream& os, IntCounting const& obj) {
    return os << obj.value;
  }
  static int getCount() { return count; }
  static void StartCounting() {
    do_counting = true;
    count = 0;
  }
  static void StopCounting() { do_counting = false; }

 private:
  int value;
  static bool do_counting;
  static int count;
};
// to count the number of copies and assignments
int IntCounting::count = 0;
bool IntCounting::do_counting = false;
// classical merge
// - creates a full temporary buffer [lo, hi)
// - copies both runs into the buffer (temp)
// - merges back into arr from the buffer
// - each element is copied exactly twice: once into temp, once back into arr
// index lo is included into the run, but index hi is not included
void merge(vector<IntCounting>& arr, int lo, int mid, int hi) {
  vector<IntCounting> temp(arr.begin() + lo,
                           arr.begin() + hi);  // copy both runs
  int i = 0;                                   // index into left run in temp
  int j = mid - lo;                            // index into right run in temp
  int k = lo;                                  // write index into arr
  int nLeft = mid - lo;
  int nRight = hi - mid;
  while (i < nLeft && j < nLeft + nRight) {
    if (temp[i] < temp[j])
      arr[k++] = temp[i++];
    else
      arr[k++] = temp[j++];
  }
  // Drain whatever remains in the left or right run.
  while (i < nLeft) arr[k++] = temp[i++];
  while (j < nLeft + nRight) arr[k++] = temp[j++];
}
// improved merge
// - creates a HALF temporary buffer [lo, mid)
// - copies left ONLY run into the buffer (temp)
// - merges back into arr from the buffer (left) and arr (right)
// - each element is copied exactly twice: once into temp, once back into arr
void mergeImproved(vector<IntCounting>& arr, int lo, int mid, int hi) {
  vector<IntCounting> temp(arr.begin() + lo, arr.begin() + mid);
  int i = 0;
  int j = mid;
  int k = lo;
  int nLeft = mid - lo;

  while (i < nLeft && j < hi) {
    if (temp[i] < arr[j])
      arr[k++] = temp[i++];
    else
      arr[k++] = arr[j++];
  }
  while (i < nLeft) arr[k++] = temp[i++];
}
// actual recursive merge sort on arr
void mergeSort(vector<IntCounting>& arr, int lo, int hi) {  // sorts arr[lo, hi)
  if (hi - lo <= 1) return;                                 // 0 or 1 element
  int mid = lo + (hi - lo) / 2;
  mergeSort(arr, lo, mid);
  mergeSort(arr, mid, hi);
#if 0  // change to 1 to test the classical merge, or 0 to test the improved
       // merge
merge(arr, lo, mid, hi); // use classical merge - implemented
#else
  mergeImproved(arr, lo, mid,
                hi);  // use improved merge - the goal of this exercise
#endif
}
// kick off merge sort on the whole array
void mergeSort(vector<IntCounting>& arr) {
  mergeSort(arr, 0, static_cast<int>(arr.size()));
}
void test0() {
  vector<IntCounting> a = {5, 2, 9, 1, 5, 6, 3, 8, 7, 4};
  IntCounting::StartCounting();
  mergeSort(a);
  IntCounting::StopCounting();
  for (IntCounting x : a) std::cout << x << ' ';  // 1 2 3 4 5 5 6 7 8 9
  std::cout << '\n';
  std::cout << "Number of copies/assignments: " << IntCounting::getCount()
            << '\n';
}
void test1() {
  vector<IntCounting> a = {14, 5, 19, 2, 8, 11, 1, 17, 9, 20, 13, 4, 15, 6,
                           18, 10, 3, 12, 7, 16};
  IntCounting::StartCounting();
  mergeSort(a);
  IntCounting::StopCounting();
  for (IntCounting x : a) std::cout << x << ' ';  // 1 2 3 4 5 5 6 7 8 9
  std::cout << '\n';
  std::cout << "Number of copies/assignments: " << IntCounting::getCount()
            << '\n';
}
int main() {
  test0();
  test1();
}