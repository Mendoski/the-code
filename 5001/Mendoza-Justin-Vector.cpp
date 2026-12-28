#include "Mendoza-Justin-Vector.hpp"

#include <array>
#include <cassert>
#include <stdexcept>

struct ThrowOnMove
{
  inline static int alive = 0;
  inline static int moves = 0;
  inline static int throwAt = 0;
  int value;

  explicit ThrowOnMove(int n) : value(n) { ++alive; }
  ThrowOnMove(ThrowOnMove&& other) noexcept : value(other.value) { ++alive; }
  ~ThrowOnMove() { --alive; }

  ThrowOnMove& operator=(ThrowOnMove&& other)
  {
    if (++moves == throwAt)
      throw std::runtime_error("move failed");
    value = other.value;
    return *this;
  }
};

void TestErase()
{
  Vector<int> v;
  auto it = v.erase(v.cbegin(), v.cend());
  assert(it == v.end() && v.empty());

  v.reserve(4);
  const auto emptyCapacity = v.capacity();
  it = v.erase(v.cbegin(), v.cend());
  assert(it == v.end() && v.empty() && v.capacity() == emptyCapacity);

  for (int n : std::array{ 10, 20, 30, 40, 50 })
    v.push_back(n);
  const auto cap = v.capacity();

  it = v.erase(v.cbegin() + 1, v.cbegin() + 3);
  assert(it == v.begin() + 1 && *it == 40);
  assert(v.size() == 3 && v.capacity() == cap);
  assert(v[0] == 10 && v[1] == 40 && v[2] == 50);

  it = v.erase(v.cbegin() + 1, v.cbegin() + 1);
  assert(it == v.begin() + 1 && v.size() == 3);
  it = v.erase(v.cend(), v.cend());
  assert(it == v.end() && v.size() == 3);

  it = v.erase(v.cbegin(), v.cbegin() + 1);
  assert(it == v.begin() && v.size() == 2 && v[0] == 40 && v[1] == 50);
  it = v.erase(v.cend() - 1, v.cend());
  assert(it == v.end() && v.size() == 1 && v[0] == 40);
  it = v.erase(v.cbegin(), v.cend());
  assert(it == v.end());
  assert(v.empty() && v.capacity() == cap);
}

void TestExceptionMidOperation()
{
  {
    Vector<ThrowOnMove> v;
    for (int n : std::array{ 1, 2, 3, 4 })
      v.emplace_back(n);
    const auto cap = v.capacity();
    assert(ThrowOnMove::alive == 4);

    ThrowOnMove::moves = 0;
    ThrowOnMove::throwAt = 2;

    bool caught = false;
    try
    {
      v.erase(v.cbegin(), v.cbegin() + 1);
    }
    catch (const std::runtime_error&)
    {
      caught = true;
    }
    ThrowOnMove::throwAt = 0;

    assert(caught && ThrowOnMove::moves == 2);
    assert(v.size() == 4 && v.capacity() == cap && ThrowOnMove::alive == 4);

    v.erase(v.cbegin() + 1, v.cbegin() + 3);
    assert(v.size() == 2 && v.capacity() == cap && ThrowOnMove::alive == 2);
    assert(v.begin()->value == 2 && (v.begin() + 1)->value == 4);
  }
  assert(ThrowOnMove::alive == 0);
}

int main()
{
  TestErase();
  TestExceptionMidOperation();
}