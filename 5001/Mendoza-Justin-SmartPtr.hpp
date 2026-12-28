template <typename T>
class SmartPtr {
 public:

  // default constructor initializes the pointer to nullptr
  SmartPtr() noexcept : ptr_(nullptr) {}

  // explicit constructor that takes a raw pointer
  explicit SmartPtr(T* ptr) noexcept : ptr_(ptr) {}

  // destructor deletes the owned object if it exists
  ~SmartPtr() { delete ptr_; }

  // copy constructor and copy assignment operator are deleted
  SmartPtr(const SmartPtr&) = delete;
  SmartPtr& operator=(const SmartPtr&) = delete;

  // move constructor transfers ownership
  SmartPtr(SmartPtr&& other) noexcept : ptr_(other.ptr_) {
    other.ptr_ = nullptr;
  }

  // move assignment operator transfers ownership
  SmartPtr& operator=(SmartPtr&& other) noexcept {
    if (this != &other) {
      delete ptr_;
      ptr_ = other.ptr_;
      other.ptr_ = nullptr;
    }
    return *this;
  }

  // gets the raw pointer
  T* get() const noexcept { return ptr_; }

  // dereferencing operator*() returns a reference to the owned object
  [[nodiscard]] T& operator*() const noexcept { return *ptr_; }

  // dereferencing operator->() returns the raw pointer to the owned object
  [[nodiscard]] T* operator->() const noexcept { return ptr_; }

  // bool conversion operator returns true if the smart pointer owns an object
  explicit operator bool() const noexcept { return ptr_ != nullptr; }

  // release() releases ownership and returns the raw pointer
  T* release() noexcept {
    T* temp = ptr_;
    ptr_ = nullptr;
    return temp;
  }

  // reset() deletes the owned object and takes ownership of a new pointer
  void reset(T* ptr = nullptr) noexcept {
    if (ptr_ != ptr) {
      delete ptr_;
      ptr_ = ptr;
    }
  }

 private:
  T* ptr_;
};