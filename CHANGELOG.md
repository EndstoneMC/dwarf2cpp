# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

## [Unreleased]

### Added
- Added `--strict` to stop at the first unhandled DWARF attribute or child tag, which is otherwise logged once and skipped
- Rebuilt a class template with several specializations as one generalized definition, followed by an `extern template` declaration for each implicit instantiation
- Declared a function template with the signature its linkage name mangles, so its parameters read `T` rather than one specialization's types
- Rebuilt an alias template with several specializations as one `template<...> using` declaration
- Printed `= default` on the copy constructor, move constructor and destructor of a class the binary passes by value, so code built against the header passes it the same way

### Changed
- Switched the Python build backend from scikit-build-core-conan to conan-py-build
- Upgraded LLVM to 22.1.7 and replaced the vendored `DWARFTypePrinter` workaround with LLVM's own
- Migrated the C++ bindings from pybind11 to nanobind, built against the stable ABI
  (`Py_LIMITED_API`) so a single `cp312-abi3` wheel covers Python 3.12+
- Omitted an enumerator's value when it follows from the one before
- Joined a declarator's name without a space after `*` and `&`, as LLVM's type printer does
- Printed an enum template argument as its enumerator, such as `Paint<Red>`, instead of Clang's cast form `Paint<(Color)0>`

### Removed
- Dropped Python 3.10 and 3.11 support (nanobind's stable ABI requires 3.12+)

### Fixed
- Kept the `&` and `&&` ref-qualifiers of member functions
- Kept the `volatile` qualifier of member functions
- Kept the return type of `operator new`, `operator delete` and `operator co_await`
- Omitted an enum's underlying type when it is the one the compiler picks by default
- Printed in-class floating-point constants as `static constexpr` and initialized non-const static members as `static inline`
- Fixed crashes on template arguments wider than 64 bits and on packs of template template parameters
- Dropped defaulted template arguments of any template where DWARF marks them, and kept the ones that are not defaulted, such as a fixed `gsl::span` extent
- Stopped qualifying names with the namespace they are declared in, and dropped `(anonymous namespace)::` from every name, using `::` for a using-declaration
- Named the parameters of declarations from their own definition, including constructors, destructors and variadic functions, and stopped taking names from an unrelated function in another unit's unnamed namespace
- Printed template value parameters as declarators with the values Clang spells, such as `void (*F)()` and `bool B = true`, and template template parameters as `template<typename...> class`
- Kept the template arguments of variable template specializations, and of class specializations built with `-gsimple-template-names`
- Printed function template specializations as `template<>` specializations of a primary declaration
- Printed one primary declaration for a class template that also has an empty-pack specialization
- Stopped crashing on alias templates built with `-gtemplate-alias`
- Read DWARF 5 type units, and stopped repeating the members of their skeleton declarations
- Printed out-of-line member function definitions that sit in another file or on another line than their declaration
- Stopped crashing on a compile unit without a compilation directory, placed DWARF 4 type-unit types under their files, and matched `--base-dir` by whole path components
- Printed arrays of function pointers, `__restrict` pointers and `_Atomic` types in full
- Stopped printing a definition a second time under a scope that cannot be named, such as `structure ::f`, and kept a lambda's parameter names
- Put `alignas` after the class key and printed the alignment of typedefs and enums as `__attribute__((aligned(N)))`, which also fixes a crash on aligned enums
- Kept the return type of a free function named like its namespace
- Decoded constants by their type's encoding, printing floats as the shortest literal, infinities and NaNs as `__builtin_huge_val()` and `__builtin_nan()`, enum constants as enumerators and valid character literals, and read `long double` and `__int128` constants instead of crashing
- Printed an out-of-line definition inside its declaration's namespace instead of closing the namespace around a qualified name
- Gave each member on a shared source line its own access specifier
- Printed the unnamed bitfields that move a later bitfield, so a record keeps its layout
- Printed a C++23 explicit object parameter as `this` instead of stopping at its method
- Printed GNU vector types with `__attribute__((__vector_size__))` instead of as arrays
- Printed `wchar_t`, `char8_t`, `char16_t` and `char32_t` template arguments, which were left empty
- Printed `static` and `thread_local` on namespace-scope variables and `thread_local` on static data members
- Rebuilt the closure of a static or namespace-scope variable as a lambda expression with its captures and signature, as in `auto add = [](int a, int b) -> int {};`, instead of as an unnamed class
- Named function and alias template specializations with their template arguments when built with `-gsimple-template-names`
- Printed `static` on internal free functions and `extern "C"` on functions with C language linkage
- Stopped with an error that says to link first on an object built with `-fdebug-types-section` and not yet linked, instead of printing wrong types
- Gave a variable template's primary declaration the type its specializations share, such as `const T zero;`, instead of the first specialization's
- Printed `__attribute__((packed))` on records whose layout shows they are packed
- Printed a member function that is only declared and called once, under its own access, instead of twice
- Printed `inline` on functions with external linkage that are defined in a header
- Qualified a template alias with its namespace or class, as in `ns::Ref<int>`
- Kept function template specializations past the eighth and record members past the fifth on one source line, such as `int a, b, c, d, e, f, g;`
- Dropped the trailing space after a declaration that a template follows on the next line
- Read member offsets, byte sizes and array counts of 128 and more as unsigned, which printed false unnamed bitfields, a false `packed` and negative array sizes
- Printed `_Complex` types with their element type, such as `_Complex double`, instead of as `complex`
- Declared the classes, unions, enums and template specializations that no unit defines, including those nested in a class, before their first use, and printed a class known only from its declaration with the members its call sites name
- Printed `[[no_unique_address]]` on members that share storage with another member, which printed records larger than in the binary
- Printed a lambda's closure type and an unnamed struct, union or enum as Clang spells them, such as `(lambda at main.cpp:4:12)` and `(unnamed enum at main.cpp:3)`, instead of as `class` and `enumeration`
- Printed records declared under `#pragma pack` with `_Pragma("pack(push, N)")` instead of an `alignas(N)` that did not compile
- Kept member function overloads that differ only in const, volatile or ref qualifiers when two units' copies of a class are merged
- Printed member alignments below the type's own as `__attribute__((aligned(N)))`, or on the typedef in DWARF 4, instead of an `alignas(N)` that did not compile
- Printed a class template's method once, at its declaration in the class, when units disagree on its line
- Defined an unnamed struct, union or enum inside the pointer, reference, array or typedef declaration that uses it, as in `static struct { int y; } *pointer;`, instead of after it

## [0.1.0] - 2026-05-16

### Added
- Initial release
- Generate C++ headers from DWARF debug information
- Support for Windows (MSVC), Linux (GCC), and macOS (Apple Clang)
- pybind11 bindings for LLVM DWARF DebugInfo
- Jinja2 template-based header generation
