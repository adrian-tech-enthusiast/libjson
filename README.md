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
- **Wrong input is refused, with the reason and its place:** a text that isn't valid JSON gives
  NULL. So does one where arrays and objects lie inside each other more than 512 levels deep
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
- **Numbers:** each one becomes a `double`. One that is too large for it, such as `1e400`, is
  refused, and one that is too small becomes 0 or the nearest number that a `double` has. Whole
  numbers up to 2^53 (9007199254740992) on both sides of 0 are exact. A longer one can become its
  neighbor, so an id of that length belongs in a string (section 6).
- **Strings:** `\u0000` is refused, because a C text can't hold it. So is half of a surrogate pair.
  The library doesn't check that the other bytes of a string are UTF-8.
- **A name that stands twice in one object:** both members stay in the tree and are written again.
  `json_find_node()` gives the first one.
- **A byte order mark** at the start of a text is refused, and the reason names it (section 8.1).

## Requirements

You need a C compiler, such as `gcc` or `clang`. These libraries come first:

| Library | Version | What it does here |
|---|---|---|
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [3.2.1](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v3.2.1) or later | gives the memory, and lets your program replace where it comes from |
| [libstr](https://github.com/adrian-tech-enthusiast/libstr#installation) | [5.6.1](https://github.com/adrian-tech-enthusiast/libstr/releases/tag/v5.6.1) or later | reads and builds texts |
| [libfile](https://github.com/adrian-tech-enthusiast/libfile#installation) | [3.4.1](https://github.com/adrian-tech-enthusiast/libfile/releases/tag/v3.4.1) or later | reads and writes files |

The build also needs this one, which is only a header. `.github/build.sh` fetches it. A program
that uses libjson doesn't need it:

| Library | Version | What it does here |
|---|---|---|
| [libnum](https://github.com/adrian-tech-enthusiast/libnum#installation) | [1.5.0](https://github.com/adrian-tech-enthusiast/libnum/releases/tag/v1.5.0) or later | tells whether a number fits an int |

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libjson/releases). These commands install
version 5.1.0:

1. Download the library and its header:

   ```bash
   VERSION=v5.1.0
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libjson/releases/download/$VERSION/libjson.so -o /usr/local/lib/libjson.so
   sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libjson/$VERSION/include/json.h -o /usr/local/include/json.h
   ```

2. Tell the system where it is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep libjson.so
   ```

To put the library into your program instead, take `libjson.a` from the same release;
[Compiling](#compiling) has the command. To build the library yourself, clone the repository, run
`.github/build.sh`, and then `sudo .github/build.sh install`, which writes to `/usr/local`, or to
the folder in `PREFIX`.

## Usage

**Who frees what:** a tree is yours, and one `json_destroy()` of its root frees all of it. A node
that you add to an array or an object belongs to that tree from then on, and a call that refuses it
frees it. Only a node that is part of a tree already is refused and stays where it is, until
`json_detach()` gives it back to you. A key, a text or a node that you find in a tree belongs to the
tree, so you never free it. The text of `json_encode()` is yours, and `allocator_free()` frees it.

### Example 1: read a file

It reads an array of objects, and prints one line for each of them:

```c
#include <stdio.h>
#include <stdlib.h>
#include <json.h>

/**
 * Print the name and the age of a person. It gives 1 when one of them is missing or wrong.
 */
static int print_person(const struct json *person) {
  // What isn't there gives NULL, and the next function refuses it. So one look is enough.
  const struct json *name_node = json_find_node(person, "name", '.');
  const char *name = json_node_to_text(name_node);
  const struct json *age_node = json_find_node(person, "age", '.');
  int age = 0;
  if (name == NULL || json_node_to_int(age_node, &age) != 0) {
    return 1;
  }

  printf("%s is %d years old.\n", name, age);
  return 0;
}

int main(void) {
  struct json_error error;
  struct json *people = json_open_with_error("people.json", &error);
  if (people == NULL) {
    char reason[JSON_ERROR_TEXT_SIZE];
    (void)json_error_text(&error, reason, sizeof(reason)); // Each reason fits into this size.
    fprintf(stderr, "people.json can't be read: %s.\n", reason);
    return EXIT_FAILURE;
  }

  // Anything else than an array of such objects is a mistake in the file.
  int failure_count = (json_type(people) == JSON_ARRAY) ? 0 : 1;
  for (struct json *person = json_first_child(people); person != NULL; person = json_next(person)) {
    failure_count += print_person(person);
  }
  json_destroy(people);
  if (failure_count != 0) {
    fprintf(stderr, "people.json must be an array of objects with a name and an age.\n");
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
```

With this file as `people.json`:

```json
[
  {"name": "Ann", "age": 30},
  {"name": "Bob", "age": 41}
]
```

it prints:

```text
Ann is 30 years old.
Bob is 41 years old.
```

Without the comma between the two objects, it prints this instead:

```text
people.json can't be read: line 3, column 3: a comma or ] is expected here.
```

### Example 2: write a text and read it

It builds an object, writes it as text, and reads one value back from the text:

```c
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <json.h>

int main(void) {
  // Build {"employee": {"name": "John", "age": 30, "city": "New York"}}. A node that is part of a
  // tree already would stay where it is. Each call takes every other one over, also when it refuses
  // it, so only the document is left to free.
  struct json *employee = json_object();
  struct json *name = json_string("John");
  struct json *age = json_number(30);
  struct json *home = json_string("New York");
  int failure_count = json_object_add(employee, "name", name);
  failure_count += json_object_add(employee, "age", age);
  failure_count += json_object_add(employee, "city", home);
  struct json *document = json_object();
  failure_count += json_object_add(document, "employee", employee);

  // A node that couldn't be made is refused too, so one look at the sum is enough.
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
  const struct json *city_node = json_find_node(decoded, "employee.city", '.');
  const char *city = json_node_to_text(city_node);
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

### Example 3: say what is wrong with a text

The comma after the second number is missing:

```c
#include <stdio.h>
#include <stdlib.h>
#include <json.h>

int main(void) {
  struct json_error error;
  struct json *numbers = json_decode_with_error("[\n  1,\n  2\n  3\n]", &error);
  if (numbers == NULL) {
    char text[JSON_ERROR_TEXT_SIZE];
    (void)json_error_text(&error, text, sizeof(text)); // Each reason fits into this size.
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

With the static libraries, the program needs none of them when it runs. Each one comes before those
that it calls:

```bash
gcc -o my_program my_program.c libjson.a libfile.a libstr.a liballocator.a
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

## How it is built

Each file of `src/` is one part, and each one calls only those above it:

| File | What it does |
|---|---|
| `read_node.c` | gives the type, the key, the neighbors and the value of one node |
| `node.c` | creates nodes, puts them into each other, and frees them |
| `find.c` | finds a node in a tree, by its path or by its place |
| `error.c` | writes down why a text or a file is refused, and finds the line and the column |
| `escape.c` | has the list of the short escapes, such as `\n`; `escape.h` tells which characters are control characters |
| `decoder.c` | refuses a text, and tells its end from a zero byte inside of it |
| `decode_string.c` | reads a string, and makes its real characters of the escapes |
| `decode_number.c` | reads a number |
| `decode_value.c` | reads the values of a text, from the outer one to the inner ones |
| `decode.c` | reads a whole text into a tree |
| `open.c` | reads a file, and decodes its text |
| `encode_string.c` | writes a string, with its escapes |
| `encode_value.c` | writes the value of each type of node |
| `encode.c` | writes a tree as a text |
| `save.c` | writes the text of a tree to a file |

So `json_open()` in `open.c` reads the file, and hands its text to `decode.c`. That lets
`decode_value.c` read the one value of the text. For each string it asks `decode_string.c`, for each
number `decode_number.c`, and `node.c` makes the nodes and links them. Where the grammar has no
place for a character, the reading ends there, and `error.c` writes the reason with its line and
column. `json_save()` goes the other way: `encode.c`, `encode_value.c`, `encode_string.c`, and then
the file.

## From version 4 to version 5

**Begin with each `json_push()`.** A refused child stayed yours in version 4. Now the library frees
it, so a `json_destroy()` of your own behind a refused call would free it a second time:

```c
// Version 4
if (json_push(array, child) != 0) {
  json_destroy(child);
}

// Version 5
int status = json_array_add(array, child);
```

The compiler finds each `json_push()`, and nothing tells you about the `json_destroy()` behind it.
Only a child that is part of a tree already isn't freed: it stays where it is.

The compiler doesn't find these two either:

- **`json_destroy()` frees the node that it gets, with what is in it.** Version 4 freed the nodes
  behind it too. A chain of nodes that you kept without an array now needs one call for each. A node
  inside a tree is taken out first, so the tree stays whole.
- **An empty part of a path is the empty name.** Version 4 left it out, so that `a..b` found what
  `a.b` finds.

Version 4 kept a member of an object as an object with one child, or as a value with a key, and some
functions took only one of the two. Now an object is one node, and its children are its values, each
with its key. Only the library fills a node, so `struct json` has no fields for you any more. The
compiler finds each of these places:

| Version 4 | Version 5 |
|---|---|
| `json_push(array, child)` | `json_array_add(array, child)` |
| `json_push(object, json_object_string("a", "b"))` | `json_object_add(object, "a", json_string("b"))` |
| `json_object("a", value)`, `json_object_number()` | `json_object()`, and `json_object_add()` for each member |
| `json_empty_object()` | `json_object()` |
| `json_push_multiple()`, `json_destroy_multiple()` | a loop over `json_array_add()`, or over `json_destroy()` |
| `json_create(type, value)` | the function for the type, such as `json_string()` |
| `node->type`, `node->key` | `json_type(node)`, `json_key(node)` |
| `node->value` of an array or an object, `node->next` | `json_first_child(node)`, `json_next(node)` |
| `node->value` of a string, a number or a truth value | `json_node_to_text()`, `json_node_to_double()`, `json_node_to_bool()` |
| `json_value_to_double()`, `json_number_value_to_int()` | `json_node_to_double()`, `json_node_to_int()` |
| `json_get_number(root, "a.b")` | `json_find_node(root, "a.b", '.')`, and `json_node_to_double()` |
| `json_number_string()`, and all other functions with a number in a string | gone: `json_number()` writes every `double` so that it is the same when it is read |

The library also does something else in these calls, and the compiler finds none of them:

- **`json_get_object()` and `json_get_array()` give the object or the array itself, also an empty
  one.** Version 4 gave NULL for an empty one, and the first member of an object that was read.
- **`json_find_node_by_index()` refuses an object.** Version 4 looked for a member with the number
  as its name.
- **`json_node_to_int()` refuses 2.75.** Version 4 cut the decimals off.
- **`json_number()` refuses "not a number" and the infinities.** Version 4 made a node that
  `json_encode()` refused later.
- **`json_save()` keeps the earlier file when something fails,** also after a power cut. It writes
  `<path>.unfinished` first, so your program needs the right to create a file in the folder. It
  waits for the disk, which takes a few milliseconds, and it refuses a pipe and a device.
- **`json_save()` replaces a symbolic link** by the new file. Version 4 wrote into the file that the
  link leads to. To write there, give the path of that file.
- **0 is `JSON_NONE` in `enum json_type`,** the answer of `json_type()` for NULL. It was
  `JSON_STRING`, and each type has the next number now.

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
