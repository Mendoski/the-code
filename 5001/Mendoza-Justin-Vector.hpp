// Vector.hpp
#pragma once
#include <algorithm>
#include <cassert>
#include <cctype>      // size_t, ptrdiff_t
#include <iterator>    // std::reverse_iterator
#include <memory>      // std::construct_at, destroy
#include <stdexcept>   // std::out_of_range
#include <type_traits> // std::is_default_constructible_v

//----------------------------------------------------------------------------

template<typename T>
class Vector
{
public:

  // Member type aliases
  //--------------------------------------------------------------------------

  using value_type = T;
  using size_type = size_t;
  using difference_type = ptrdiff_t;

  // The rest derive from value_type
  using reference = value_type&;
  using const_reference = const value_type&;
  using pointer = value_type*;
  using const_pointer = const value_type*;
  using iterator = value_type*;
  using const_iterator = const value_type*;
  using reverse_iterator = std::reverse_iterator<iterator>;
  using const_reverse_iterator = std::reverse_iterator<const_iterator>;

  // Constructors
  //--------------------------------------------------------------------------

  constexpr Vector() noexcept = default;

  explicit constexpr Vector(size_type count)
  {
    if (count > capacity())
      Grow(count);

    for (size_type i = 0; i < count; ++i, ++end_)
      std::construct_at(end_);
  }

  template<typename Range>
  constexpr Vector(std::from_range_t, Range&& range)
  {
    assign(std::begin(range), std::end(range));
  }

  template<typename InputIt >
  constexpr Vector(InputIt first, InputIt last)
  {
    assign(first, last);
  }

  constexpr Vector(const Vector& other) // copy constructor
  {
    assign(other.begin(), other.end());
  }

  constexpr Vector(Vector&& other) noexcept // move constructor
    : begin_(other.begin_),
    end_(other.end_),
    capacity_(other.capacity_)
  {
    other.begin_ = nullptr;
    other.end_ = nullptr;
    other.capacity_ = nullptr;
  }

  // Destructor
  //--------------------------------------------------------------------------

  constexpr ~Vector() noexcept
  {
    Validate();
    DestructAndFree(begin_, end_);
  }

  // Assignment
  //--------------------------------------------------------------------------

  constexpr Vector& operator=(const Vector& /*other*/) // copy assign
  {
    // To be implemented
    return *this;
  }

  constexpr Vector& operator=(Vector&& other) noexcept // move assign
  {
    // This short implementation is correct, too:
    //    swap(other);
    //    return *this;
    // However, the swap idiom only frees memory when other's destructor
    // eventually runs. In most cases, e.g. for temporary objects, the 
    // destructor runs immediately, but it's not guaranteed for every 
    // calling pattern. The version below frees the memory immediately.

    if (this == &other)
      return *this;

    DestructAndFree(begin_, end_);

    begin_ = other.begin_;
    end_ = other.end_;
    capacity_ = other.capacity_;

    other.begin_ = nullptr;
    other.end_ = nullptr;
    other.capacity_ = nullptr;

    return *this;
  }

  // Iterators
  //--------------------------------------------------------------------------

  [[nodiscard]] constexpr iterator begin() noexcept
  {
    Validate();
    return begin_;
  }

  [[nodiscard]] constexpr const_iterator begin() const noexcept
  {
    Validate();
    return begin_;
  }

  [[nodiscard]] constexpr const_iterator cbegin() const noexcept
  {
    Validate();
    return begin_;
  }

  [[nodiscard]] constexpr reverse_iterator rbegin() noexcept
  {
    Validate();
    return reverse_iterator(end_);
  }

  [[nodiscard]] constexpr const_reverse_iterator rbegin() const noexcept
  {
    Validate();
    return const_reverse_iterator(end_);
  }

  [[nodiscard]] constexpr const_reverse_iterator crbegin() const noexcept
  {
    Validate();
    return const_reverse_iterator(end_);
  }

  [[nodiscard]] constexpr iterator end() noexcept
  {
    Validate();
    return end_;
  }

  [[nodiscard]] constexpr const_iterator end() const noexcept
  {
    Validate();
    return end_;
  }

  [[nodiscard]] constexpr const_iterator cend() const noexcept
  {
    Validate();
    return end_;
  }

  [[nodiscard]] constexpr reverse_iterator rend() noexcept
  {
    Validate();
    return reverse_iterator(begin_);
  }

  [[nodiscard]] constexpr const_reverse_iterator rend() const noexcept
  {
    Validate();
    return const_reverse_iterator(begin_);
  }

  [[nodiscard]] constexpr const_reverse_iterator crend() const noexcept
  {
    Validate();
    return const_reverse_iterator(begin_);
  }

  // Capacity/Size
  //--------------------------------------------------------------------------

  [[nodiscard]] constexpr bool empty() const noexcept
  {
    Validate();
    return begin_ == end_;
  }

  [[nodiscard]] constexpr size_type size() const noexcept
  {
    Validate();
    return static_cast<size_type>(end_ - begin_);
  }

  [[nodiscard]] constexpr size_type capacity() const noexcept
  {
    Validate();
    return static_cast<size_type>(capacity_ - begin_);
  }

  constexpr void reserve(size_type newCapacity)
  {
    if (newCapacity > capacity())
      Grow(newCapacity);
  }

  // Element access
  //--------------------------------------------------------------------------

  [[nodiscard]] constexpr reference operator[](size_type pos) noexcept
  {
    assert(pos < size());
    Validate();
    return *(begin_ + pos);
  }

  [[nodiscard]] constexpr const_reference operator[](size_type pos) const noexcept
  {
    assert(pos < size());
    Validate();
    return *(begin_ + pos);
  }

  [[nodiscard]] constexpr reference at(size_type pos)
  {
    if (pos >= size())
      throw std::out_of_range("Vector::at(): pos out of range");
    return operator[](pos);
  }

  [[nodiscard]] constexpr const_reference at(size_type pos) const
  {
    if (pos >= size())
      throw std::out_of_range("Vector::at(): pos out of range");
    return operator[](pos);
  }

  [[nodiscard]] constexpr reference front() noexcept
  {
    assert(!empty());
    Validate();
    return *begin_;
  }

  [[nodiscard]] constexpr const_reference front() const noexcept
  {
    assert(!empty());
    Validate();
    return *begin_;
  }

  [[nodiscard]] constexpr reference back() noexcept
  {
    assert(!empty());
    Validate();
    return *(end_ - 1);
  }

  [[nodiscard]] constexpr const_reference back() const noexcept
  {
    assert(!empty());
    Validate();
    return *(end_ - 1);
  }

  [[nodiscard]] constexpr pointer data() noexcept
  {
    Validate();
    return begin_;
  }

  [[nodiscard]] constexpr const_pointer data() const noexcept
  {
    Validate();
    return begin_;
  }

  // Insertion
  //--------------------------------------------------------------------------

  constexpr void push_back(const T& value)
  {
    static_assert(std::is_copy_constructible_v<value_type>);
    emplace_back(value);
  }

  constexpr void push_back(T&& value)
  {
    static_assert(std::is_move_constructible_v<value_type>);
    emplace_back(std::move(value));
  }

  template< typename... Args >
  constexpr reference emplace_back(Args&&... args)
  {
    Validate();
    if (end_ == capacity_)
    {
      // Construct new element before growing in case args refers to current vector
      T tmp(std::forward<Args>(args)...);
      Grow(GetNewCapacity());
      if constexpr (std::is_move_constructible_v<value_type>)
        std::construct_at(end_, std::move(tmp));
      else
        std::construct_at(end_, tmp);
    }
    else
    {
      std::construct_at(end_, std::forward<Args>(args)...);
    }
    return *(end_++);
  }

  constexpr void assign(size_type count, const T& value)
  {
    static_assert(std::is_copy_constructible_v<value_type>);
    RepeatIterator<T> first(std::addressof(value), count);
    RepeatIterator<T> last(count);
    return assign(first, last);
  }

  template<typename InputIt>
  constexpr void assign(InputIt first, InputIt last)
  {
    static_assert(std::is_copy_constructible_v<value_type>);
    if constexpr (std::random_access_iterator<InputIt>)
      assert(first <= last);
    if constexpr (std::is_convertible_v<InputIt, const_iterator>)
    {
      // If input range is pointers, ensure they're outside *this
      assert(first < begin_ || first >= end_);
      assert(last < begin_ || last >= end_);
    }
    clear();
    size_type count = static_cast<size_type>(std::distance(first, last));
    if (count > capacity())
      Grow(count);

    for (; first != last; ++first, ++end_)
      std::construct_at(end_, *first);
  }

  constexpr iterator insert(const_iterator cpos, size_type count, const T& value)
  {
    static_assert(std::is_copy_constructible_v<value_type>);
    assert(cpos >= begin_);
    assert(cpos <= end_);
    RepeatIterator<T> first(std::addressof(value), count);
    RepeatIterator<T> last(count);
    return insert(cpos, first, last);
  }

  template<typename InputIt>
  constexpr iterator insert(const_iterator /*cpos*/, InputIt /*first*/, InputIt /*last*/)
  {
    // To be implemented
    return {};
  }

  constexpr iterator insert(const_iterator cpos, const T& value)
  {
    static_assert(std::is_copy_constructible_v<value_type>);
    assert(cpos >= begin_);
    assert(cpos <= end_);
    if (end_ == capacity_)
    {
      // Construct new element before growing in case arg refers to current vector
      T tmp(value);
      return insert(cpos, std::addressof(tmp), std::addressof(tmp) + 1);
    }

    return insert(cpos, std::addressof(value), std::addressof(value) + 1);
  }

  constexpr void resize(size_type /*newSize*/)
  {
    // To be implemented
  }

  // Removal
  //--------------------------------------------------------------------------

  constexpr void clear() noexcept
  {
    // Capacity must be unchanged; call destructors but leave raw memory allocated
    Validate();
    std::destroy(begin_, end_);
    end_ = begin_;
    assert(size() == 0);
  }

  constexpr void pop_back() noexcept(std::is_nothrow_destructible_v<T>)
  {
    assert(!empty());
    erase(end_ - 1);
  }

  constexpr iterator erase(const_iterator cpos)
  {
    return erase(cpos, cpos + 1);
  }

  constexpr iterator erase(const_iterator cfirst, const_iterator clast)
    noexcept(std::is_nothrow_move_assignable_v<value_type>)
  {
    static_assert(std::is_move_assignable_v<value_type>);
    Validate();

    assert(cfirst >= begin_ && cfirst <= end_);
    assert(clast >= cfirst && clast <= end_);

    iterator first = const_cast<iterator>(cfirst);
    iterator last = const_cast<iterator>(clast);
    const size_type originalCapacity = capacity();
    const size_type originalSize = size();

    if (first == last)
    {
      Validate();
      assert(size() == originalSize);
      assert(capacity() == originalCapacity);
      return first;
    }

    const difference_type erasedCount = last - first;
    iterator newEnd = std::move(last, end_, first);
    std::destroy(newEnd, end_);
    end_ = newEnd;

    Validate();
    assert(first >= begin_ && first <= end_);
    assert(size() == originalSize - static_cast<size_type>(erasedCount));
    assert(capacity() == originalCapacity);
    return first;
  }

  constexpr void swap(Vector& other) noexcept
  {
    Validate();
    other.Validate();
    std::swap(begin_, other.begin_);
    std::swap(end_, other.end_);
    std::swap(capacity_, other.capacity_);
  }

private:

  // Implementation
  //--------------------------------------------------------------------------

  T* begin_{nullptr}; // Contiguous sequence of size() elements type T
  T* end_{nullptr}; // Invariant: always >= begin_
  T* capacity_{nullptr}; // Invariant: always >= end_

  // Alternate implementation:
  // T*        begin_   { nullptr };
  // size_type size_    { 0 }; // Invariant: always <= capacity_
  // size_type capacity_{ 0 }; // Invariant: always >= size_

private:

  // Helpers
  //--------------------------------------------------------------------------

  template<typename U>
  class RepeatIterator
  {
  public:
    using iterator_category = std::random_access_iterator_tag;
    using value_type = U;
    using difference_type = std::ptrdiff_t;
    using pointer = const value_type*;
    using reference = const value_type&;

    constexpr RepeatIterator() noexcept = delete;

    constexpr RepeatIterator(const U* value, size_t count) noexcept
      : value_(value),
      count_(count) // begin iterator
    {
      assert(value != nullptr);
    }

    explicit constexpr RepeatIterator(size_t count) noexcept
      : count_(count),
      index_(count) // end iterator
    {}

    constexpr reference operator*() const noexcept
    {
      assert(value_ != nullptr); // logic error
      assert(index_ < count_);   // logic error
      return *value_;
    }

    constexpr RepeatIterator& operator++() noexcept
    {
      assert(index_ < count_);
      ++index_;
      return *this;
    }

    constexpr difference_type operator-(const RepeatIterator& rhs) const noexcept
    {
      return static_cast<difference_type>(index_) -
        static_cast<difference_type>(rhs.index_);
    }

    constexpr bool operator==(const RepeatIterator& rhs) const noexcept
    {
      return index_ == rhs.index_;
    }

    constexpr auto operator<=>(const RepeatIterator& rhs) const noexcept
    {
      return index_ <=> rhs.index_;
    }

    // Note that operator<=> is not technically valid for forward iterators,
    // only for random access iterators. operator<=> is included to 
    // demonstrate an example spaceship implementation. This class
    // *could* be updated to random_access_iterator_tag with the addition
    // of +, -, +=, -= and operator[], but those features are unnecessary
    // in the context of Vector<T>.

  private:
    const U* value_{nullptr};
    size_t   count_{0};
    size_t   index_{0};

    // Alternate implementation: value_ and size_t remaining_, starting at
    // count and decrementing until it reaches zero. This makes the iterator 
    // smaller in size, but operator++ needs to decrement remaining_, 
    // comparison operators must flip their compares, and it makes it 
    // harder to debug +=, -= and operator[] if those members were needed.
  };

  constexpr size_type GetNewCapacity() const
  {
    // Typical growth pattern: 0, 4, 8, 16, 32, ...
    constexpr size_t kStartCapacity = 4;
    constexpr float kGrowthFactor = 2.0f; // typically between 1.5 and 2.0
    static_assert(kStartCapacity > 0);
    static_assert(kGrowthFactor > 1.1f);

    const float newCapAsFloat = static_cast<float>(size()) * kGrowthFactor;
    const size_type newCapInt = static_cast<size_type>(newCapAsFloat);
    const size_type newCapacity = std::max(kStartCapacity, newCapInt);
    assert(newCapacity > size());
    return newCapacity;
  }

  static constexpr pointer AllocBuffer(size_type count)
  {
    if (count > std::numeric_limits<size_type>::max() / sizeof(T))
      throw std::length_error("Vector::AllocBuffer: size overflow");
    const size_type bytes = count * sizeof(T);
    return static_cast<pointer>(::operator new(bytes));
  }

  static constexpr void DestructAndFree(pointer first, pointer last) noexcept
  {
    std::destroy(first, last); // ~T() on [first,last)
    ::operator delete(first);  // free memory
  }

  constexpr void Grow(size_type newCapacity)
  {
    assert(newCapacity > capacity()); // never shrinks vector

    // Allocate uninitialized buffer; operator new may throw
    pointer newBuffer = AllocBuffer(newCapacity);

    // Move or copy construct existing elements to new buffer
    size_type constructedCount = 0;
    const size_type count = size();
    try
    {
      for (size_type i = 0; i < count; ++i, ++constructedCount)
      {
        if constexpr (std::is_nothrow_move_constructible_v<value_type>)
          std::construct_at(newBuffer + i, std::move(begin_[i]));
        else
          std::construct_at(newBuffer + i, begin_[i]); // may throw
      }
    }
    catch (...)
    {
      // If constructor throws, roll back to original state
      DestructAndFree(newBuffer, newBuffer + constructedCount);
      throw; // propagate exception
    }

    // Destroy old elements and free old buffer
    DestructAndFree(begin_, end_);

    // Reset pointers; existing iterators are invalidated
    begin_ = newBuffer;
    end_ = newBuffer + count;
    capacity_ = newBuffer + newCapacity;
  }

  constexpr void Validate() const noexcept // no-op in release builds
  {
    // invariants
    assert(begin_ <= end_);
    assert(end_ <= capacity_);
  }

}; // end class Vector<T>

// Free functions
//----------------------------------------------------------------------------

template<typename T>
[[nodiscard]] constexpr bool operator==(const Vector<T>& lhs, const Vector<T>& rhs)
{
  return (std::ranges::equal(lhs, rhs));
}

template<typename T>
[[nodiscard]] constexpr bool operator!=(const Vector<T>& lhs, const Vector<T>& rhs)
{
  return (!(lhs == rhs));
}

template<typename T, class U = T>
constexpr Vector<T>::size_type erase(Vector<T>& c, const U& value)
{
  static_assert(std::is_move_assignable_v<T>); // requirement on std::remove
  const auto it = std::remove(c.begin(), c.end(), value);
  const auto count = c.end() - it;
  c.erase(it, c.end());
  return static_cast<Vector<T>::size_type>(count);
}

//=============================================================================