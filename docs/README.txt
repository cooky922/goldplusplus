README for gold++
==================================

gold++ is a mini library for latest C++
which provides a set of various tools depending
on the usage.

+ What are the goals?
  -> to apply modern C++ features
     in solving various problems
  -> to simplify and relax semantics of some entities
  -> to serve as simple wrapper for some APIs

+ Want to see list of items and headers?
  -> see [README.items.txt]

+ Want to see list of changelog for the past patches?
  -> see [README.changelogs.txt]

+ Want to see the plan for future versions?
  -> see [README.roadmap.txt]

Specific Requirements of gold++ Library
---------------------------------------
upon building and using library:
+ OS: Windows
+ Compiler: GCC 15 +
+ Language Version: C++26

upon using library:
+ Static Library: [libgold++.a]

History of gold++ Library
-------------------------
Upcoming
+ [gold++.v4]
  | expected to be released in June 2025 (postponed)
  | expected to be released in September 2024 (postponed)

Released
+ [gold++.v3]
  | released on August 20, 2023
  | pre-released on August 5, 2023

+ [gold++.v2]
  | released on August 28, 2022
  | pre-released on July 31, 2022

+ [gold++.v1]
  | released on December 31, 2021

Categories
------------
+ [gold++.text] Text processing
  + [gold++.text.format] Text Formatting
  + [gold++.text.demangling] Name Demangling
  + [gold++.text.charset] Character Sets
  + [gold++.text.ascii] ASCII Character Sets (New)

+ [gold++.io] I/O Routines
  + [gold++.io.console] Terminal or Console API

+ [gold++.meta] Metaprogramming
  + [gold++.meta.types] Type Aliases and Names
  + [gold++.meta.concepts] Type Concepts
  + [gold++.meta.traits] Type Traits
    + [gold++.meta.traits.invocable] Invocable Type Traits
  + [gold++.meta.pack] Parameter Pack Algorithms
  + [gold++.meta.sequence] Meta Sequences
    + [gold++.meta.sequence.values] Value Sequences
    + [gold++.meta.sequence.types] Type Sequences

+ [gold++.utility] Utility
  + [gold++.utility.ops] General purpose functions and casts
  + [gold++.utility.program] Program behavior changing Functions
  + [gold++.utility.stacktrace] Stacktrace
  + [gold++.utility.scope_guard] Scope Guard
  + [gold++.utility.clipboard] Clipboard API
  + [gold++.utility.any] Type-safe and Type-erased Type
  + [gold++.utility.expected] Result Type

+ [gold++.functional] Functional
  + [gold++.functional.functions] Function types
  + [gold++.functional.bind] Partial Binders
  + [gold++.functional.compose] Function Composition
  + [gold++.functional.overload] Function Overloading

+ [gold++.tuples] Tuple Facilities
+ [gold++.ranges] Ranges
  + [gold++.ranges.iterators] Range Iterators
  + [gold++.ranges.algo] Range Algorithms
  + [gold++.ranges.to] Range Conversion
  + [gold++.ranges.views] Range Views

+ [gold++.containers] Containers
  + [gold++.containers.struct] Structural Containers

+ [gold++.memory] Memory Management
  + [gold++.memory.smart_ptr] Smart Pointers
  + [gold++.memory.alloc] Allocators
  + [gold++.memory.algo] Memory Algorithms

+ [gold++.coro] Coroutine
  + [gold++.coro.traits] Coroutine Traits
  + [gold++.coro.generator] Generators
  + [gold++.coro.lazy] Lazy Coroutine

+ [gold++.numeric] Numeric
  + [gold++.numeric.random] Random Generation
  + [gold++.numeric.ratio] Compile-time Ratio
  + [gold++.numeric.traits] Numeric Traits
  + [gold++.numeric.sat_op] Saturated Integer Operations
  + [gold++.numeric.ext_int] Extended Integer Types [[preview]]
  + [gold++.numeric.math.numbers] Math Constants
  + [gold++.numeric.math.linalg] Linear Algebra [[preview]]
  + [gold++.numeric.math.stat] Statistics [[preview]]

+ [gold++.canvas] Canvas [[preview]]

~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

TOOLS FOR BUILDING LIBRARY
=============================
1) Dynamic Lib DLL -> Static Lib .a (interface)
    | gendef <dll-name>.dll
    | dlltool --def <dll-name>.def --dllname <dll-name>.dll --output-lib lib<dll-name>.a

2) Output Symbols
    | gcc-nm -C <lib-name>.a

TWO MODES OF USING GOLD++ LIBRARY
============================
gold++ modifications to libstdc++
    | defined _GLIBCXX_EXTENDED_WITH_GOLDPLUSPLUS under <bits/c++config.h>
        | changes:
            + <mutex> -> temporary fix (define __once_proxy)

debugging mode
    | with '-g'
    | with '-fno-omit-frame-pointer'
    | with linker flag '-Wl,--disable-nxcompat -Wl,--disable-high-entropy-va -Wl,--disable-dynamicbase'

non-debugging mode (production mode)
    | with '-O3'
    | with '-flto'
    | with '-s'
    | <gold/stacktrace> cannot be used

with SDL 2
    | link with "C:\MINGW-GCC\mingw64\x86_64-w64-mingw32\lib\libiconv.dll.a"
    | link with "C:\MINGW-GCC\nonstdlib\lib\libSDL2main.a"
    | link with "C:\MINGW-GCC\nonstdlib\lib\libSDL2.dll.a"
