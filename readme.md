# `regi`

## description

a c++ library to facilitate hardware register configuration and device communication

### note on c++ code and compatibility with compilers on github CI runners
it seems the ubuntu-latest runner only has gcc13, so we cant use some of the latest c++23 features, which is a bummer. a solution would be to configure the CI run environment to install the latest gcc before building. for now, i will refrain from using c++ features that cant compile with gcc13

## compile and test this project with `cmake` presets

build and run tests on the host:
```bash
$ cmake --workflow apple-clang-debug
```

cross-compile the library using the `stm32f3` toolchain
> NOTE: for now, this cmake target probably doesnt compile anything
> TODO: i will eventually add a sample project to show the library compiles with a cross-compiler. necessary since the tests only compile on host machines
```bash
$ cmake --workflow stm32f3-debug
```

### cmake notes

- use `cmake --build <build-dir> -LAH` to list all the available `option()` settings. use `-LH` to omit `option()` settings marked as 'advanced'
- [this](https://discourse.cmake.org/t/looking-for-general-advice-on-using-toolchain-files/4596) is a forum post asking exactly the questions i have about cmake toolchain files. BUT IT REMAINS UNANSWERED !!!!

- TODO: summarize and document all the cmake build/configure options available, eg `"PROJECT_ENABLE_WARNINGS_AS_ERRORS": true` in the preset file

## debug notes
- I JUST CRASHED THE COMPILER WHAT !!!!!??!?!?!
```bash
% cmake --workflow apple-clang-release
Executing workflow step 1 of 3: configure preset "apple-clang-release"

-- Configuring done (0.1s)
-- Generating done (0.0s)
-- Build files have been written to: /Users/colinhk/code/stm32/nucleo-f303k8/mpu6050/build/apple-clang-release

Executing workflow step 2 of 3: build preset "apple-clang-release"

[3/6] Building CXX object tests/CMakeFiles/all-tests.dir/regi.cpp.o
FAILED: [code=1] tests/CMakeFiles/all-tests.dir/regi.cpp.o 
/usr/bin/c++  -I/Users/colinhk/code/stm32/nucleo-f303k8/mpu6050/src/../include -isystem /Users/colinhk/code/stm32/nucleo-f303k8/mpu6050/build/apple-clan
g-release/_deps/googletest-src/googletest/include -isystem /Users/colinhk/code/stm32/nucleo-f303k8/mpu6050/build/apple-clang-release/_deps/googletest-sr
c/googletest -O3 -DNDEBUG -std=c++2b -arch arm64 -fcolor-diagnostics -O3 -g0 -Wall -Wextra -Wshadow -Wcast-align -Wunused -Wpedantic -Wconversion -Wsign
-conversion -Wnull-dereference -Wdouble-promotion -Wformat=2 -Wtype-limits -Wno-unused-parameter -Wno-error=unused-parameter -Wno-psabi -Wnon-virtual-dt
or -Wold-style-cast -Woverloaded-virtual -Wno-unused-private-field -Wno-error=unused-private-field -Werror -fsanitize=address,undefined,pointer-compare,
pointer-subtract -MD -MT tests/CMakeFiles/all-tests.dir/regi.cpp.o -MF tests/CMakeFiles/all-tests.dir/regi.cpp.o.d -o tests/CMakeFiles/all-tests.dir/reg
i.cpp.o -c /Users/colinhk/code/stm32/nucleo-f303k8/mpu6050/tests/regi.cpp
clang++: error: unable to execute command: Segmentation fault: 11
clang++: error: clang frontend command failed due to signal (use -v to see invocation)
Apple clang version 16.0.0 (clang-1600.0.26.6)
Target: arm64-apple-darwin24.6.0
Thread model: posix
InstalledDir: /Applications/Xcode.app/Contents/Developer/Toolchains/XcodeDefault.xctoolchain/usr/bin
clang++: note: diagnostic msg: 
********************

PLEASE ATTACH THE FOLLOWING FILES TO THE BUG REPORT:
Preprocessed source(s) and associated run script(s) are located at:
clang++: note: diagnostic msg: /var/folders/lz/01fh084574zf3f1_bdwpzsqr0000gn/T/regi-5b9993.cpp
clang++: note: diagnostic msg: /var/folders/lz/01fh084574zf3f1_bdwpzsqr0000gn/T/regi-5b9993.sh
clang++: note: diagnostic msg: Crash backtrace is located in
clang++: note: diagnostic msg: /Users/colinhk/Library/Logs/DiagnosticReports/clang_<YYYY-MM-DD-HHMMSS>_<hostname>.crash
clang++: note: diagnostic msg: (choose the .crash file that corresponds to your crash)
clang++: note: diagnostic msg: 

********************
[5/6] Building CXX object tests/CMakeFiles/all-tests.dir/set_power_mode.cpp.o
ninja: build stopped: subcommand failed.
```
- NOTE: it seems that removing the requires() clause from the lambda in mputils::transform allows the compiler to not crash

- june 30 2026: clang crashed when trying to compile some previous versions of the code. i then tried to update my machine's compiler, which required me to update macos and the xcode command line tools. this process of updating the tools was a little unintuitive, so i put some tips below:
    - if xcode app is installed, then `xcode-select --install <command line tools label>` alone will not update the default compiler `clang`; in addition, you need to switch the dev tools path via `xcode-select -s /Library/Developer/CommandLineTools/` after installing the tools. this will make the default compilers point to the latest compiler versions in the command line tools installation, instead of the xcode app isntallation

- NOTE: i just got done updating the mputils code to use typelist<> instead of std::tuple<>. the problem was bc some tmp algorithms might end up instantiateing `tuple<void>{}`, which is illegal. i just found out about `std::decalval<>()` which might have saved all this work; perhaps using `declval(std::tuple<void>)` would have given us the desired behaviour without changing everyhing to `typelist<>`. oh well... keep that in mind for the future

- NOTE: i think we should add `std::remove_cvref_t<>` everywhere we check type compatibility so users can pass const/volatile-qualified types to tmp algorithms.

- BUG: mysterious error when compiling with gcc on ubuntu-latest (also occurs with gcc on compiler explorer). `error: 'found_list' has not been defined`, where `found_list` is a type alias result of `typelist_cat<>` (usually in `mputils::find_type_if<>`).
    - SOLUTION: change the implementation of `typelist_cat<>` to remove the lambda:
    ```c++
    template <typename... Typelists>
    using typelist_cat
        // = decltype([]() { return (Typelists{} + ... + typelist<>{}); }()); // old
        = decltype((Typelists{} + ... + typelist<>{})); // new
    ```
    idk WHY this works; idk why the lambda approach is wrong, but without the lambda is indeed simpler anyway
    - TODO: find out what the problem is with using a lambda inside decltype() in this way. i use this trick in many places, so i suspect the issue is with the `+` operator and parameter pack somehow ?

- BUG: (might be related to previous bug) `error: '<expression error>' in namespace 'regi::mputils' does not name a type` (occurs for `... = regi::mputils::find_type_if<HasLabelEqualToTarget::template fn, bit_ranges>;`)
