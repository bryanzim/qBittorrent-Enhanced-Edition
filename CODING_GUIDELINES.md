# Coding Guidelines

All new code **must** follow the following coding guidelines. First-party C++ already in the tree **must** also follow these guidelines and `.cursor/rules/cpp-style.mdc`.

If you make changes in a file that still uses another coding style, make sure that you follow these guidelines for your changes. After merging or integrating upstream qBittorrent or qBittorrent Enhanced Edition, reapply these guidelines and `.cursor/rules/cpp-style.mdc` to incoming first-party C++. \
For programming languages other than C++ (e.g. JavaScript) used in this repository and submodules, unless otherwise specified, coding guidelines listed here applies as much as possible.

**Note 1:** I will not take your head if you forget and use another style. However, most probably the request will be delayed until you fix your coding style. \
**Note 2:** Format first-party C++ with the `.clang-format` file in the root folder. The rules in `.cursor/rules/cpp-style.mdc` apply to the entire first-party C++ tree. After merging or integrating upstream qBittorrent or qBittorrent Enhanced Edition, reapply those rules to incoming first-party C++. Leave `src/base/3rdparty` unchanged. \
**Note 3:** There is also a style for QtCreator but it doesn't cover all cases. In QtCreator `Tools->Options...->C++->Code Style->Import...` and choose the `codingStyleQtCreator.xml` file found in the root folder.

## Table Of Contents

* [1. New lines &amp; curly braces](#1-new-lines--curly-braces)
  * [a. Function blocks, class/struct definitions, namespaces](#a-function-blocks-classstruct-definitions-namespaces)
  * [b. Other code blocks](#b-other-code-blocks)
  * [c. Blocks in switch's case labels](#c-blocks-in-switchs-case-labels)
  * [d. If-else statements](#d-if-else-statements)
  * [e. Single statement if blocks](#e-single-statement-if-blocks)
  * [f. Braces on every branch](#f-braces-on-every-branch)
  * [g. Brace enclosed initializers](#g-brace-enclosed-initializers)
* [2. Indentation](#2-indentation)
* [3. File encoding and line endings](#3-file-encoding-and-line-endings)
* [4. Initialization lists](#4-initialization-lists)
* [5. Enums](#5-enums)
* [6. Names](#6-names)
  * [a. Type names and namespaces](#a-type-names-and-namespaces)
  * [b. Variable names](#b-variable-names)
  * [c. Private member variable names](#c-private-member-variable-names)
* [7. Header inclusion order](#7-header-inclusion-order)
* [8. Include guard](#8-include-guard)
* [9. Misc](#9-misc)
* [10. Git commit message](#10-git-commit-message)
* [11. Not covered above](#11-not-covered-above)

---

## 1. New lines & curly braces

### a. Function blocks, class/struct definitions, namespaces

```c++
int myFunction(int a)
{
    // code
}

void myFunction() {} // empty body

MyClass::MyClass(int* parent)
    : m_parent{ parent }
{
    // initialize
}

int MyClass::myMethod(int a)
{
    // code
}

class MyOtherClass
{
public:
    // code

protected:
    // code

private:
    // code
};

namespace Name
{
    // code
}

// Lambdas
[](int arg1, int arg2) -> bool { return arg1 < arg2; }

[this](int arg)
{
    this->acc += arg;
}
```

### b. Other code blocks

```c++
if (condition)
{
    // code
}

for (int a = 0; a < b; ++a)
{
    // code
}

switch (a)
{
case 1:
    // blah
case 2:
    // blah
default:
    // blah
}

{
    // code
}
```

### c. Blocks in switch's case labels

```c++
switch (var)
{
case 1:
    {
        // declare local variables
        // code
    }
    break;
case 2:
    {
        // declare local variables
        // code
    }
    break;
default:
    // code
}
```

### d. If-else statements

The `else if`/`else` must be on their own lines:

```c++
if (condition)
{
    // code
}
else if (condition)
{
    // code
}
else
{
    // code
}
```

### e. Single statement if blocks

`if`, `for`, `while`, `do`, and `else` bodies are wrapped in braces, including a single statement:

```c++
if (condition)
{
    a = a + b;
}

if (a > 0)
{
    return;
}

while (p)
{
    // ...
    if (!b)
    {
        continue;
    }
}
```

### f. Braces on every branch

Every branch of an `if` / `else` chain uses braces.

```c++
if (a < b)
{
    do(a);
}
else if (a > b)
{
    do(b);
    do(d);
}
else
{
    do(c);
}
```

### g. Brace enclosed initializers

Do not put a space between the name and `{`. When the braces are not empty, put a space after `{` and before `}`.

```c++
Class obj{}; // empty
Class obj{ expr };
Class obj{ expr1, /*...,*/ exprN };
QVariantMap map{ { "key1", 5 }, { "key2", 10 } };
```

Leave a default constructor implicit when Qt meta-type or container code default-constructs the type with `{}`. Keep parentheses when braces would change meaning. Fill constructors such as `std::vector<T>(count)`, `std::vector<T>(count, value)`, `QString(count, ch)`, `QByteArray(size, ch)`, and `QList<T>(size, value)` stay parenthesized. Keep constructor declarations as `Type()`, not `Type{}`. Keep destructor declarations as `~Type()`. When a default constructor is `explicit`, write `Type{}` in `return` statements and default arguments instead of `{}`. After merging or integrating upstream qBittorrent or qBittorrent Enhanced Edition, reapply these initializer rules to incoming first-party C++.

## 2. Indentation

4 spaces.

## 3. File encoding and line endings

UTF-8 and Unix-like line ending (LF). Unless some platform specific files need other encodings/line endings.

## 4. Initialization lists

Initialization lists should be vertical. This will allow for more easily readable diffs. The initialization colon should be indented and in its own line along with first argument. The rest of the arguments should be indented too and have the comma prepended.

```c++
myClass::myClass(int a, int b, int c, int d)
    : m_a{ a }
    , m_b{ b }
    , m_c{ c }
    , m_d{ d }
{
    // code
}
```

## 5. Enums

Enums should be vertical. This will allow for more easily readable diffs. The members should be indented.

```c++
enum Days
{
    Monday,
    Tuesday,
    Wednesday,
    Thursday,
    Friday,
    Saturday,
    Sunday
};
```

## 6. Names

All names should be camelCased.

### a. Type names and namespaces

Type names and namespaces start with Upper case letter (except POD types).

```c++
class ClassName {};

struct StructName {};

enum EnumName {};

using SomeList = QList<ClassName>;

namespace NamespaceName
{
}
```

### b. Variable names

Variable names start with lower case letter.

```c++
int myVar;
```

### c. Private member variable names

Private member variable names start with lower case letter and should have ```m_``` prefix.

```c++
class MyClass
{
    int m_myVar;
}
```

## 7. Header inclusion order

The headers should be placed in the following group order:

1. Module header (in .cpp)
2. Other qBittorrent headers, in quotes
3. External libraries (Boost, libtorrent, Qt, and other angle-bracket headers that are not the C or C++ standard library and not the operating system)
4. Operating-system headers, in one `#ifdef` / `#elif defined` chain. On Windows, `<winsock2.h>` comes before `<Windows.h>`.
5. C and C++ standard headers

The headers should be ordered lexicographically within each group. `.clang-format` sorts case-sensitively, so uppercase names come before lowercase names in the same group. \
Put Qt detection headers such as `<QtSystemDetection>` after the module header and before any `Q_OS_*` or `QT_VERSION` include conditional. \
Keep a conditional that belongs to one group at the bottom of that group. \
A conditional that pulls in headers from several groups stays with the earliest group it needs. \
Keep a trailing `.moc` include last. \
Include Lua headers before LuaBridge headers, even when lexicographic order would put LuaBridge first. \
After merging or integrating upstream qBittorrent or qBittorrent Enhanced Edition, reapply these include-order rules to incoming first-party C++.

Example:

```c++
// file: examplewidget.cpp

#include "examplewidget.h"

#include "anothermodule.h"
#include "base/bittorrent/infohash.h"
#include "ui_examplewidget.h"

#include <QtVersionChecks>
#include <boost/circular_buffer.hpp>
#include <boost/version.hpp>
#include <libtorrent/session.hpp>
#include <libtorrent/version.hpp>

#ifdef Q_OS_WIN
#include <winsock2.h>
#include <Windows.h>
#elif defined(Q_OS_MACOS)
#include <CoreFoundation/CoreFoundation.h>
#endif

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
```

## 8. Include guard

`#pragma once` must be used instead of a "classic include guard":

```c++
// examplewidget.h

#pragma once

#include <QWidget>

class ExampleWidget : public QWidget
{
    // (some code omitted)
};

```

## 9. Misc

After merging or integrating upstream qBittorrent or qBittorrent Enhanced Edition, reapply the C++ style rules in this section and in `.cursor/rules/cpp-style.mdc` to incoming first-party C++.

* Line breaks for long lines with operation:

  ```c++
  a += "b"
    + "c"
    + "d";
  ```

* **auto** keyword

  We allow the use of the **auto** keyword only where it is strictly necessary (for example, to declare a lambda object, etc.), or where it **enhances** the readability of the code. \
  Declarations for which one can gather enough information about the object interface (type) from its name or the usage pattern (an iterator or a loop variable are good examples of clear patterns) or the right part of the expression nicely fit here.

  When weighing whether to use an auto-typed variable please think about potential reviewers of your code, who will read it as a plain diff (on github.com, for instance). \
  Please make sure that such reviewers can understand the code completely and without excessive effort.

  Some valid use cases:

  * Container iteration and casts:

    ```c++
    template <typename List>
    void doSomethingWithList(const List& list)
    {
        foreach (const auto& item, list)
        {
            // we don't know item type here so we use 'auto' keyword
            // do something with item
        }
    }

    for (auto it = container.begin(), end = container.end(); it != end; ++it)
    {
        // we don't need to know the exact iterator type,
        // because all iterators have the same interface
    }

    auto* const spinBox = static_cast<QSpinBox*>(sender());
    // we know the variable type based on the right-hand expression
    ```

  * Notice the spaces in the following specific situations:

    ```c++
    // Before and after the assignment and other binary (and ternary) operators there should be a space
    // There should not be a space between increment/decrement and its operand
    a += 20;
    a = (b <= MAX_B ? b : MAX_B);
    ++a;
    --b;
    for (int a = 0; a < b; ++b)
    {
    }
    // Range-based for loop, spaces before and after the colon
    for (auto i : container)
    {
    }
    // Derived class, spaces before and after the colon
    class Derived : public Base
    {
    };
    ```

* When to omit lambda return type

  There are advantages to explicitly specifying the return type of a lambda. It helps the compiler (and especially the reader) easily understand
  the return type and leaves no ambiguity. It also helps the compiler emit useful error messages when something goes wrong in the lambda body. \
  You may omit the return type when the following conditions apply:
  1. The lambda is defined inline as an input parameter for another function, which already restricts the lambda's return type.

  Examples:

  ```c++
  // Cannot omit return type
  const auto findMetricIndex = [](const char* const name) -> int
  {
      const int index = lt::find_metric_idx(name);
      assert(index >= 0);
      return index;
  };

  // Return type omittable
  std::ranges::all_of(strings, [](const std::string& url)
  {
      return url.starts_with("magnet:");
  });
  ```

* Prefer pre-increment, pre-decrement operators

  ```c++
  ++i, --j;  // yes
  i++, j--;  // no
  ```

* private/public/protected must not be indented

* Preprocessor commands must go at line start

* Method definitions aren't allowed in header files

## 10. Git commit message

1. Limit the subject line to 50 characters. Subject should contain only the very essence of the changes (you should avoid extra details and internals)
2. Separate subject from body with a blank line
3. Capitalize the subject line
4. Do not end the subject line with a period
5. Use the imperative mood in the subject line (it's like you're ordering the program to do something (e.g. "Don't create temporary substrings"))
6. Wrap the body at 72 characters
7. Use the body to explain what and why vs. how
8. If commit fixes a reported issue, mention it in the message body (e.g. `Closes #4134.`)

## 11. Not covered above

If something isn't covered above, just follow the same style the file you are editing has. After merging or integrating upstream qBittorrent or qBittorrent Enhanced Edition, reapply `.cursor/rules/cpp-style.mdc` to incoming first-party C++ even when the surrounding file still has leftover upstream style. Reapply these rules only to C++ code, and leave the contents of string and character literals unchanged. \
*This guide is not exhaustive and the style for a particular piece of code not specified here will be determined by project members on code review.*
