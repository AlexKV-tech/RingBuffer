# RingBuffer

Fixed-size SPSC ring buffer (`std::atomic` indices, `alignas(64)`).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/ring_buf
```
