#include <array>
#include <atomic>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <thread>
#include <utility>

template <typename T, size_t Sz> struct ring_buf {
  static_assert(Sz > 0);

  static constexpr size_t ReservedSz = Sz + 1;
  std::array<T, ReservedSz> data{};
  alignas(64) std::atomic<size_t> head{0};
  alignas(64) std::atomic<size_t> tail{0};

  ring_buf() = default;
  ring_buf(const ring_buf &) = delete;
  ring_buf &operator=(const ring_buf &) = delete;
  ring_buf(ring_buf &&) = delete;
  ring_buf &operator=(ring_buf &&) = delete;

  bool push(const T &val) noexcept { return push_impl(val); }
  bool push(T &&val) noexcept { return push_impl(std::move(val)); }

  bool pop(T &result) noexcept {
    size_t h = head.load(std::memory_order_acquire);
    size_t t = tail.load(std::memory_order_relaxed);
    if (h == t)
      return false;

    result = std::move(data[t]);
    tail.store(next_idx(t), std::memory_order_release);
    return true;
  }

  constexpr size_t capacity() const noexcept { return Sz; }

  // Approximate when producer and consumer run concurrently.
  size_t length() const noexcept {
    size_t h = head.load(std::memory_order_acquire);
    size_t t = tail.load(std::memory_order_acquire);
    return (h >= t) ? (h - t) : (ReservedSz - t + h);
  }

private:
  static constexpr size_t next_idx(size_t idx) noexcept {
    return (idx + 1 == ReservedSz) ? 0 : idx + 1;
  }

  template <typename U> bool push_impl(U &&val) noexcept {
    size_t h = head.load(std::memory_order_relaxed);
    size_t t = tail.load(std::memory_order_acquire);
    size_t next_head = next_idx(h);
    if (next_head == t)
      return false;

    data[h] = std::forward<U>(val);
    head.store(next_head, std::memory_order_release);
    return true;
  }
};

static void check(bool ok, const char *msg) {
  if (!ok) {
    std::cerr << "FAIL: " << msg << '\n';
    std::abort();
  }
}

int main() {
  {
    ring_buf<int, 3> rb;
    int x = 0;
    check(!rb.pop(x), "empty pop");
    check(rb.capacity() == 3, "capacity");

    check(rb.push(1), "push 1");
    check(rb.push(2), "push 2");
    check(rb.push(3), "push 3");
    check(!rb.push(4), "full push");
    check(rb.length() == 3, "length 3");

    check(rb.pop(x) && x == 1, "pop 1");
    check(rb.pop(x) && x == 2, "pop 2");
    check(rb.push(4), "wrap push 4");
    check(rb.push(5), "wrap push 5");
    check(!rb.push(6), "wrap full");

    check(rb.pop(x) && x == 3, "pop 3");
    check(rb.pop(x) && x == 4, "pop 4");
    check(rb.pop(x) && x == 5, "pop 5");
    check(!rb.pop(x), "empty at end");
  }

  {
    ring_buf<std::unique_ptr<int>, 2> rb;
    check(rb.push(std::make_unique<int>(10)), "push ptr 10");
    check(rb.push(std::make_unique<int>(20)), "push ptr 20");
    check(!rb.push(std::make_unique<int>(30)), "full ptr");

    std::unique_ptr<int> p;
    check(rb.pop(p) && *p == 10, "pop ptr 10");
    check(rb.pop(p) && *p == 20, "pop ptr 20");
    check(!rb.pop(p), "empty ptr");
  }

  {
    constexpr int N = 100'000;
    ring_buf<int, 1024> rb;

    std::thread producer([&] {
      for (int i = 0; i < N; ++i) {
        while (!rb.push(i))
          std::this_thread::yield();
      }
    });

    std::thread consumer([&] {
      int val = 0;
      for (int expected = 0; expected < N; ++expected) {
        while (!rb.pop(val))
          std::this_thread::yield();
        check(val == expected, "spsc order");
      }
    });

    producer.join();
    consumer.join();
    check(rb.length() == 0, "spsc end empty");
  }

  std::cout << "ok\n";
  return 0;
}
