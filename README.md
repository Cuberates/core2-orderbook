# Orderbook
- A C++20 API for managing BUY/SELL orders on High-frequency trading systems. Designed to be header-only, strongly typed, thread-safe, and modular for efficient in high-volumn trading sessions, while being maintainable. 

# High-level Design
- Order (Abstraction of Order)
    - OrderSymbol : 32-bit encoded
    - OrderId : 64-bit unsigned
    - OrderSide (BUY/SELL) : 32-bit enumerated 
    - Quantity : 64-bit unsigned
    - Price : 64-bit unsigned

- Orderbook.hpp
    - Orders : List
    - BuySide : List of OrderId
    - SellSide : List of OrderId
    - MatchOrder (OrderId) 
    - RemoveOrder (OrderId) 
    - ViewOrder (OrderId)

Orders are indexed and match upon executions. Orders that are not matched are inserted in two either the BUY or SELL.   


# Building
## Requirements
- CMake 3.20 or newer
- A C++20 compiler (tested with Apple Clang 21 on macOS arm64)
- Git and network access for the first configure, which downloads [GoogleTest](https://github.com/google/googletest) 1.18.0

On macOS:
```bash
xcode-select --install
```
```bash
brew install cmake
```
## Build and test
Run from the repository root.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
```
```bash
cmake --build build
```
```bash
ctest --test-dir build --output-on-failure
```
For an optimized build, configure a separate directory with `-B build-release -DCMAKE_BUILD_TYPE=Release`, then build that directory.

To start clean, delete the build directory and configure again.

Tests use GoogleTest and live in `tests/`. To build without tests and skip the download, configure with `-DBUILD_TESTING=OFF`.

To check for data races, build with ThreadSanitizer (Clang or GCC):

```bash
cmake -S . -B build-tsan -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS=-fsanitize=thread
```

```bash
cmake --build build-tsan
```

```bash
ctest --test-dir build-tsan --output-on-failure
```

## Using the library
The library is header-only. From another CMake project:

```cmake
add_subdirectory(path/to/orderbook)
target_link_libraries(your_target PRIVATE orderbook::orderbook)
```
