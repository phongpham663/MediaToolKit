# MediaToolKit — A Lightweight C++11 Network Programming Framework

![Linux](https://github.com/cvedix/MediaToolKit/actions/workflows/linux.yml/badge.svg)
![macOS](https://github.com/cvedix/MediaToolKit/actions/workflows/macos.yml/badge.svg)
![Windows](https://github.com/cvedix/MediaToolKit/actions/workflows/windows.yml/badge.svg)

[Tiếng Việt](README.md)

## Project Highlights
- Built on C++11 with no raw pointers — stable, reliable, and easy to maintain; straightforward cross-platform portability with clean and concise code.
- Uses an epoll + thread pool + async network I/O model for superior concurrent performance.
- Extensively tested for stability and performance — suitable for commercial server projects.
- Supports Linux, macOS, iOS, Android, and Windows.
- Learn more: [ZLMediaKit](https://github.com/ZLMediaKit/ZLMediaKit)

## Features

- **Network Library**
  - TCP/UDP client with a simple, thread-safe API — no need to deal with raw socket operations.
  - TCP/UDP server using a template-based Session model — build high-performance servers quickly by implementing only the session logic.
  - Comprehensive socket operation wrappers.

- **Thread Library**
  - Easy-to-use timer implemented with threads.
  - Semaphore.
  - Thread group.
  - Simple thread pool supporting synchronous and asynchronous task execution, compatible with `std::function` and lambda expressions.

- **Utility Library**
  - File operations.
  - `std::cout`-style logging with color highlighting, source code location, and async output.
  - INI configuration file read/write.
  - Observer-pattern message broadcaster.
  - Smart-pointer-based resource pool — no explicit memory deallocation needed.
  - Ring buffer supporting both active reads and event-driven reads.
  - MySQL connection pool with placeholder-based (`?`) SQL generation; supports sync and async operations.
  - Simple multi-threaded SSL/TLS encryption/decryption.
  - Command-line parser for building configurable applications.
  - And other useful utilities.

## Network I/O Support

|              | Linux (Android)       | Windows               | macOS (iOS/Unix)   |
|:------------:|:---------------------:|:---------------------:|:------------------:|
| Multiplexing | epoll / select        | wepoll (iocp) / select | kqueue / select   |
| UDP          | recvmmsg / sendmmsg   | recvfrom / WSASend    | recvfrom / sendto  |
| TCP          | recvfrom / sendmsg    | recvfrom / WSASend    | recvfrom / sendmsg |

## Building

### Linux
- Environment: Ubuntu 16.04 64-bit + GCC 5.4 (minimum GCC 4.7), CMake 3.5.1
```bash
cd MediaToolKit
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --parallel $(nproc)
```

### macOS
- Environment: macOS Sierra (10.12.1) + Xcode 8.3.1, Homebrew 1.1.3, CMake 3.8.0
```bash
cd MediaToolKit
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --parallel $(sysctl -n hw.ncpu)
```

### iOS
- Environment: See macOS build instructions.
```bash
cd MediaToolKit
mkdir -p build && cd build
# Generate Xcode project
cmake .. -DCMAKE_TOOLCHAIN_FILE=../cmake/iOS.cmake -DIOS_PLATFORM=SIMULATOR64 -G "Xcode"
```

### Android
- Environment: macOS Sierra + Xcode 8.3.1, Homebrew, CMake 3.8.0, [android-ndk-r14b](https://dl.google.com/android/repository/android-ndk-r14b-darwin-x86_64.zip)
```bash
cd MediaToolKit
export ANDROID_NDK_ROOT=/path/to/ndk
mkdir -p build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK_ROOT/build/cmake/android.toolchain.cmake
cmake --build .
```

### Windows
- Environment: Windows 10, Visual Studio 2017, [OpenSSL](http://slproweb.com/download/Win32OpenSSL-1_1_0f.exe), [MySQL Client](https://dev.mysql.com/downloads/file/?id=472430), [CMake GUI](https://cmake.org/files/v3.10/cmake-3.10.0-rc1-win32-x86.msi)

```
1. Open the project with cmake-gui and generate the Visual Studio solution files.
2. Open MediaToolKit.sln with Visual Studio 2017.
3. Select the Release build configuration.
4. Build in order: MediaToolKit_static → MediaToolKit_shared → ALL_BUILD → INSTALL.
5. Locate the output files and run the test cases.
6. Installed headers and libraries are placed in the root of the drive containing the source code.
```

## License

The original code of this project is licensed under the **MIT License** — free to use in both commercial and non-commercial projects as long as copyright notices are retained.

This project also includes small portions of third-party open-source code. For commercial use, please review and replace those portions as needed. Any commercial disputes or intellectual property issues arising from the use of this project are unrelated to the project and its author — users bear full legal responsibility.

## Q&A

**What is the performance like?**

Built on MediaToolKit, the author implemented a full streaming media server — [ZLMediaKit](https://github.com/ZLMediaKit/ZLMediaKit). Benchmark results are available at [benchmark.md](https://github.com/ZLMediaKit/ZLMediaKit/blob/master/benchmark.md).

**How stable is this library?**

The library has been rigorously tested with Valgrind and under heavy load for extended periods. The author has also used it to build multiple production projects. In practice, it has proven to be highly stable — capable of running continuously for months without a watchdog script.

**Getting many errors when building on Windows?**

The core code was primarily developed on macOS/Linux, and some source files use UTF-8 encoding without BOM. Since Windows does not handle BOM-less UTF-8 well, if you encounter compilation errors, try adding a BOM header to the affected files before rebuilding.

## Contact

- Email: <1213642868@qq.com> (For project-related or network programming questions, please open an Issue instead — direct emails will not be answered)
- QQ Group: 542509000
