# libjson

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libjson/actions/workflows/unit-tests.yml) |

A C library that reads JSON ([RFC 8259](https://www.rfc-editor.org/rfc/rfc8259)) into a tree of
nodes, builds and searches that tree, and writes it back as text.

## Features

- **Reading and writing:** `json_decode()` and `json_encode()` for a text, `json_open()` and
  `json_save()` for a file.
- **Building:** one function for each type of value, and `json_array_add()` and `json_object_add()`
  to put one node into another.
- **Searching:** find a node by its path, such as `employee.name`, or by its place in an array, or
  walk through all children with `json_first_child()` and `json_next()`.
- **Strings as JSON defines them:** an escape such as `\n` or `\u00e9` becomes its character when a
  text is read, and a character that needs an escape gets one when it is written.
- **Wrong input is refused, with the reason and its place:** a text that isn't valid JSON gives NULL.
  So does one where arrays and objects lie inside each other more than 512 levels deep
  (`JSON_MAX_DEPTH`).
- **No surprises for your program:** the library prints nothing, and its memory comes from
  liballocator, so your program decides about both.

## Standards and papers

| Source | What the library takes from it | Where |
|---|---|---|
| [RFC 8259, The JavaScript Object Notation (JSON) Data Interchange Format](https://www.rfc-editor.org/rfc/rfc8259) (IETF, 2017, STD 90) | the whole grammar: white space and values (sections 2 and 3), objects and arrays (4 and 5), numbers (6), strings (7) | `json_decode()`, `json_encode()` |
| [ECMA-404, The JSON data interchange syntax](https://ecma-international.org/publications-and-standards/standards/ecma-404/) (3rd edition, 2026) | the same grammar, from the other standards body: sections 4 to 9 | the same functions |
| [RFC 3629, UTF-8, a transformation format of ISO 10646](https://www.rfc-editor.org/rfc/rfc3629) (IETF, 2003, STD 63), section 3 | the bytes of a character that a text gives as `\uXXXX` | `json_decode()` |

RFC 8259 leaves some things open, or allows a limit (section 9). This is what the library does:

- **Depth:** arrays and objects lie inside each other at most 512 levels deep.
- **Numbers:** each one becomes a `double`. One that is too large for it, such as `1e400`, is refused,
  and one that is too small becomes 0 or the nearest number that a `double` has.
- **Strings:** `\u0000` is refused, because a C text can't hold it. So is half of a surrogate pair. The
  library doesn't check that the other bytes of a string are UTF-8.
- **A name that stands twice in one object:** both members stay in the tree and are written again.
  `json_find_node()` gives the first one.
- **A byte order mark** at the start of a text is refused.

## Requirements

You need a C compiler, such as `gcc` or `clang`. These libraries come first:

| Library | Version | What it does here |
|---|---|---|
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [2.1.0](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v2.1.0) or later | gives the memory, and lets your program replace where it comes from |
| [libstr](https://github.com/adrian-tech-enthusiast/libstr#installation) | [5.1.0](https://github.com/adrian-tech-enthusiast/libstr/releases/tag/v5.1.0) or later | reads and builds texts |
| [libfile](https://github.com/adrian-tech-enthusiast/libfile#installation) | [3.0.0](https://github.com/adrian-tech-enthusiast/libfile/releases/tag/v3.0.0) or later | reads and writes files |

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libjson/releases). These commands install
version 4.0.3:

1. Download the library and its header:

   ```bash
   VERSION=v4.0.3
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libjson/releases/download/$VERSION/libjson.so -o /usr/local/lib/libjson.so
   sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libjson/$VERSION/include/json.h -o /usr/local/include/json.h
   ```

2. Tell the system where it is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep libjson.so
   ```

To put the library into your program instead, link `libjson.a` from the same release, and after it
`libfile.a`, `libstr.a` and `liballocator.a`, in this order. To build both yourself, clone the
repository, run `.github/build.sh`, and then `sudo .github/build.sh install`, which writes to
`/usr/local`, or to the folder in `PREFIX`.

## Usage

### Example 1: write a text and read it

It builds an object, writes it as text, and reads one value back from the text:

```c
#include <allocator.h>
#include <json.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
  // Build {"employee": {"name": "John", "age": 30, "city": "New York"}}.
  struct json *employee = json_object();
  int failure_count = json_object_add(employee, "name", json_string("John"));
  failure_count += json_object_add(employee, "age", json_number(30));
  failure_count += json_object_add(employee, "city", json_string("New York"));
  struct json *document = json_object();
  failure_count += json_object_add(document, "employee", employee);
  // A node that could not be made is refused here too, so one look at the sum is enough.
  if (failure_count != 0) {
    json_destroy(document);
    return EXIT_FAILURE;
  }

  // The text is the caller's to free.
  char *text = json_encode(document);
  json_destroy(document);
  if (text == NULL) {
    return EXIT_FAILURE;
  }
  printf("%s\n", text);

  // Read the text, and find a value by its path.
  struct json *decoded = json_decode(text);
  allocator_free(text);
  const char *city = json_node_to_text(json_find_node(decoded, "employee.city", '.'));
  if (city == NULL) {
    json_destroy(decoded);
    return EXIT_FAILURE;
  }
  printf("The city is %s.\n", city);
  json_destroy(decoded);
  return EXIT_SUCCESS;
}
```

It prints:

```text
{"employee":{"name":"John","age":30,"city":"New York"}}
The city is New York.
```

### Example 2: say what is wrong with a text

The comma after the second number is missing:

```c
#include <json.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
  struct json_error error;
  struct json *numbers = json_decode_with_error("[\n  1,\n  2\n  3\n]", &error);
  if (numbers == NULL) {
    char text[JSON_ERROR_TEXT_SIZE];
    json_error_text(&error, text, sizeof(text));
    printf("The numbers can't be read: %s.\n", text);
  }
  json_destroy(numbers);
  return EXIT_SUCCESS;
}
```

It prints:

```text
The numbers can't be read: line 4, column 3: a comma or ] is expected here.
```

### Compiling

Save an example as `my_program.c`, and link it with the libraries:

```bash
gcc -o my_program my_program.c -ljson -lallocator
```

## API

Each function is described in [`include/json.h`](include/json.h):

| Function | What it does |
|---|---|
| `json_decode()`, `json_encode()` | convert between a text and a tree of nodes |
| `json_open()`, `json_save()` | the same, for a file |
| `json_decode_with_error()`, `json_open_with_error()`, `json_error_text()` | read a text or a file, and say why and where it was refused |
| `json_string()`, `json_number()`, `json_bool()`, `json_null()`, `json_array()`, `json_object()` | make a node of each type |
| `json_array_add()`, `json_object_add()` | put a node into an array, or into an object under a key |
| `json_detach()` | take a node out of its array or object |
| `json_find_node()`, `json_find_node_by_index()` | find a node by its path or its place |
| `json_count()` | count the elements of an array or the members of an object |
| `json_get_object()`, `json_get_array()` | find an object or an array by its path |
| `json_type()`, `json_key()`, `json_first_child()`, `json_next()` | tell what a node is and what it is called, and walk through a tree |
| `json_node_to_text()`, `json_node_to_double()`, `json_node_to_int()`, `json_node_to_bool()` | read a node's value, or refuse the node |
| `json_destroy()` | free a node with everything in it |

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests.
3. Open a pull request that says what you changed and why.

## License

This library is licensed under the GNU General Public License v3.0. See [LICENSE](LICENSE).

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
