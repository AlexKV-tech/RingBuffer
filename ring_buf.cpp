#include <array>
#include <atomic>
#include <iostream>

template <typename T, size_t Sz> struct ring_buf {
  static constexpr size_t ReservedSz = Sz + 1;
  std::array<T, ReservedSz> data;
  std::atomic<size_t> head{0};
  std::atomic<size_t> tail{0};

  bool push(T &&val) noexcept {
    size_t h = head.load(std::memory_order_relaxed);
    size_t t = tail.load(std::memory_order_acquire);
    size_t next_head = h + 1;
    if (next_head == ReservedSz)
      next_head = 0;
    if (next_head == t)
      return false;

    data[h] = std::move(val);
    head.store(next_head, std::memory_order_release);
    return true;
  }
  bool pop(T &result) noexcept {
    size_t h = head.load(std::memory_order_acquire);
    size_t t = tail.load(std::memory_order_relaxed);
    if (h == t)
      return false;
    result = std::move(data[t]);
    size_t new_tail = t + 1;
    if (new_tail == ReservedSz)
      new_tail = 0;
    tail.store(new_tail, std::memory_order_release);
    return true;
  }
  size_t capacity() const noexcept { return Sz; }
  size_t length() const noexcept {
    size_t h = head.load(std::memory_order_acquire);
    size_t t = tail.load(std::memory_order_acquire);
    return (h >= t) ? h - t : ((Sz - t + 1) + h);
  }
};

int main() {
  ring_buf<int, 3> rb;
  std::cout << rb.push(10);
  return 0;
}