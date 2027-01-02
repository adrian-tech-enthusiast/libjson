# libjson

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libjson/actions/workflows/unit-tests.yml) |

A C library that reads JSON ([RFC 8259](https://www.rfc-editor.org/rfc/rfc8259)) into a tree of
nodes, builds and searches that tree, and writes it back as text.

## Features

- **Reading and writing:** `json_decode()` and `json_encode()` for a text, `json_open()` and
  `json_save()` for a file.
- **Building without a question after each step:** one function for each type of value, and
  `json_array_add()` and `json_object_add()` to put one node into another. A tree remembers what
  went wrong, and `json_encode()` and `json_save()` refuse it and say why.
- **Long lists of numbers in one block:** `json_numbers()`, `json_add_numbers()` and
  `json_add_sizes()` take a whole array, such as the weights of a model. Each number takes 8 bytes
  there, and 72 as a node of its own.
- **Searching:** find a node by its path, such as `employee.name`, or by its place in an array, or
  walk through all children with `json_first_child()` and `json_next()`.
- **Strings as JSON defines them:** an escape such as `\n` or `\u00e9` becomes its character when a
  text is read, and a character that needs an escape gets one when it is written.
- **Settings with one call for each:** `json_read_int()` and its siblings read a member with its
  limits, and the reason names it: the member "port" is above 65535. `json_read_numbers()` reads a
  whole list into an array of your program, or leaves the array as it was. `json_add_int()` and its
  siblings add a member. `json_check_members()` refuses a name that the program doesn't know, so a
  typing mistake is no silent usual value, and a name that is there twice.
- **Wrong input is refused, with a status, the reason and its place:** a text that isn't valid JSON
  gives NULL. So does one where arrays and objects lie inside each other more than 512 levels deep
  (`JSON_MAX_DEPTH`).
- **A file has a limit:** `json_open()` takes the most bytes that your program wants to read, so a
  path such as `/dev/zero` can't take all the memory.
- **No surprises for your program:** the library prints nothing, and its memory comes from
  liballocator, so your program decides about both.
- **Several threads** can use it at the same time, each with a tree of its own: the library keeps
  nothing between two calls.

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
- **Texts of numbers:** a number is written with as few digits as `printf()` needs for a text that
  gives the same number again: 3.14 is `3.14`, and the sum of 0.1 and 0.2 is `0.30000000000000004`.
  A whole number up to 2^53 stands in full, and a larger one can have an exponent, such as `1e+16`.
- **Strings:** `\u0000` is refused, because a C text can't hold it. So is half of a surrogate pair.
  The library doesn't check that the other bytes of a string are UTF-8.
- **A name that stands twice in one object:** both members stay in the tree and are written again.
  `json_find()` gives the first one.
- **A byte order mark** at the start of a text is refused, and the reason names it (section 8.1).

## Requirements

You need a C compiler, such as `gcc` or `clang`. These libraries come first:

| Library | Version | What it does here |
|---|---|---|
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [4.2.2](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v4.2.2) or later | gives the memory, and lets your program replace where it comes from |
| [libstr](https://github.com/adrian-tech-enthusiast/libstr#installation) | [6.6.0](https://github.com/adrian-tech-enthusiast/libstr/releases/tag/v6.6.0) or later | reads and builds texts |
| [libfile](https://github.com/adrian-tech-enthusiast/libfile#installation) | [4.4.0](https://github.com/adrian-tech-enthusiast/libfile/releases/tag/v4.4.0) or later | reads and writes files |

The build also needs these two, which are only headers. `.github/build.sh` fetches them. A program
that uses libjson doesn't need them:

| Library | Version | What it does here |
|---|---|---|
| [libnum](https://github.com/adrian-tech-enthusiast/libnum#installation) | [2.2.0](https://github.com/adrian-tech-enthusiast/libnum/releases/tag/v2.2.0) or later | tells whether a number is a whole one |
| [libutf8](https://github.com/adrian-tech-enthusiast/libutf8#installation) | [1.1.1](https://github.com/adrian-tech-enthusiast/libutf8/releases/tag/v1.1.1) or later | writes the character of a `\uXXXX`, and finds a byte order mark |

Only the tests need [libtest](https://github.com/adrian-tech-enthusiast/libtest) and
[libprng](https://github.com/adrian-tech-enthusiast/libprng), and `.github/build.sh` fetches them.

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libjson/releases). These commands install
version 6.5.0:

1. Download the library and its headers:

   ```bash
   VERSION=v6.5.0
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libjson/releases/download/$VERSION/libjson.so.6 -o /usr/local/lib/libjson.so.6
   sudo ln -sf libjson.so.6 /usr/local/lib/libjson.so
   for header in json json_file json_find json_members json_status_codes json_text json_tree; do
     sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libjson/$VERSION/include/$header.h -o /usr/local/include/$header.h
   done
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

**Who frees what:** a tree is yours, and one `json_destroy(&tree)` of its root frees all of it and
sets your pointer to NULL. A node that you add to an array or an object belongs to that tree from
then on, and one that can't be added is freed. Only a node that is part of a tree already stays
where it is. A name, a text or a node that you find in a tree belongs to the tree, so you never free
it. The text of `json_encode()` is yours, and `allocator_free()` frees it.

**What a call answers:** a call that can fail in more than one way gives an `enum json_status`, and
`JSON_OK` is 0. A call that gives a tree or a text gives NULL when it refuses, and writes the status
and the reason into a `struct json_error`. Who doesn't want to know gives NULL in its place.

### Example 1: read a file

It reads an array of objects, and prints one line for each of them:

```c
#include <stdio.h>
#include <stdlib.h>
#include <json.h>

/**
 * The most bytes of a file that this program reads: 1 MB. JSON_NO_LIMIT takes every file.
 */
#define LARGEST_FILE 1000000

/**
 * Print the name, the age and the home of a person, or what is wrong with them. It gives the
 * status.
 */
static enum json_status print_person(const struct json *person) {
  const char *const names[] = {"name", "age", "home"};
  struct json_error error;
  const char *name = NULL;
  int age = 0;
  double home[2] = {0.0};
  enum json_status status = json_check_members(person, names, NULL, 3, &error);
  if (status == JSON_OK) {
    status = json_read_text(person, "name", 1, JSON_NO_LIMIT, &name, &error);
  }
  if (status == JSON_OK) {
    status = json_read_int(person, "age", 0, 150, &age, &error);
  }
  if (status == JSON_OK) {
    status = json_read_numbers(person, "home", home, 2, &error);
  }
  if (status != JSON_OK) {
    fprintf(stderr, "A person in people.json is wrong: %s.\n", error.reason);
    return status;
  }

  printf("%s is %d years old, and lives at %g, %g.\n", name, age, home[0], home[1]);
  return JSON_OK;
}

int main(void) {
  struct json_error error;
  struct json *people = json_open("people.json", LARGEST_FILE, &error);
  if (people == NULL) {
    char reason[JSON_ERROR_TEXT_SIZE];
    json_error_text(&error, reason);
    fprintf(stderr, "people.json can't be read: %s.\n", reason);
    return EXIT_FAILURE;
  }

  if (json_type(people) != JSON_ARRAY) {
    fprintf(stderr, "people.json must be an array of objects.\n");
    json_destroy(&people);
    return EXIT_FAILURE;
  }

  int mistake_count = 0;
  const struct json *person = json_first_child(people);
  while (person != NULL) {
    mistake_count += (print_person(person) != JSON_OK);
    person = json_next(person);
  }
  json_destroy(&people);
  return (mistake_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

With this file as `people.json`:

```json
[
  {"name": "Ann", "age": 30, "home": [40.42, -3.7]},
  {"name": "Bob", "age": 41, "home": [51.5, -0.13]}
]
```

it prints:

```text
Ann is 30 years old, and lives at 40.42, -3.7.
Bob is 41 years old, and lives at 51.5, -0.13.
```

Without the comma between the two objects, it prints this instead:

```text
people.json can't be read: line 3, column 3: a comma or ] is expected here.
```

And with 410 as the age of Bob, this is its second line:

```text
A person in people.json is wrong: the member "age" is above 150.
```

### Example 2: write a text and read it

It builds an object, writes it as text, and reads one value back from the text:

```c
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <json.h>

int main(void) {
  // Build {"employee": {"name": "John", "age": 30, "city": "New York"}}. The inner object is the
  // document's, so only the document is left to free.
  struct json *document = json_object();
  struct json *employee = json_add_object(document, "employee");
  json_add_text(employee, "name", "John");
  json_add_int(employee, "age", 30);
  json_add_text(employee, "city", "New York");

  // Whatever went wrong before, such as a member without memory, is said here.
  struct json_error error;
  char *text = json_encode(document, &error);
  json_destroy(&document);
  if (text == NULL) {
    fprintf(stderr, "The document can't be written: %s.\n", error.reason);
    return EXIT_FAILURE;
  }
  printf("%s\n", text);

  // Read the text, and find a value by its path.
  struct json *decoded = json_decode(text, NULL);
  allocator_free(text);
  const struct json *city_node = json_find_path(decoded, "employee.city", '.');
  const char *city = json_node_to_text(city_node);
  if (city != NULL) {
    printf("The city is %s.\n", city);
  }
  json_destroy(&decoded);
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
  struct json *numbers = json_decode("[\n  1,\n  2\n  3\n]", &error);
  if (numbers == NULL) {
    char text[JSON_ERROR_TEXT_SIZE];
    json_error_text(&error, text);
    printf("The numbers can't be read: %s.\n", text);
  }
  json_destroy(&numbers);
  return EXIT_SUCCESS;
}
```

It prints:

```text
The numbers can't be read: line 4, column 3: a comma or ] is expected here.
```

### Example 4: write a long list of numbers

One call takes the whole array, and the tree holds it in one block:

```c
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <json.h>

int main(void) {
  const size_t shape[] = {1, 3};
  const double weights[] = {0.5, -1.25, 3.0};
  struct json *layer = json_object();
  json_add_sizes(layer, "shape", shape, 2);
  json_add_numbers(layer, "weights", weights, 3);

  struct json_error error;
  char *text = json_encode(layer, &error);
  json_destroy(&layer);
  if (text == NULL) {
    fprintf(stderr, "The layer can't be written: %s.\n", error.reason);
    return EXIT_FAILURE;
  }
  printf("%s\n", text);
  allocator_free(text);
  return EXIT_SUCCESS;
}
```

It prints:

```text
{"shape":[1,3],"weights":[0.5,-1.25,3]}
```

`json_decode()` makes an array of this text as of every other one, with a node for each number.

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

`json.h` includes the other headers, and each of them can stand alone. Each function is described
where it stands:

| Header | Function | What it does |
|---|---|---|
| [`json_text.h`](include/json_text.h) | `json_decode()`, `json_encode()` | convert between a text and a tree of nodes |
| [`json_file.h`](include/json_file.h) | `json_open()`, `json_save()` | the same, for a file |
| [`json_status_codes.h`](include/json_status_codes.h) | `json_error_text()` | makes one sentence of a reason and its place |
| | `json_refuse()` | writes a refusal of your own into the same error, for what only your library can know about its objects |
| | `json_status_text()` | gives the sentence for a status |
| [`json_tree.h`](include/json_tree.h) | `json_string()`, `json_number()`, `json_bool()`, `json_null()`, `json_array()`, `json_object()` | make a node of each type |
| | `json_numbers()`, `json_node_to_numbers()` | make a node of a whole array of numbers, and give them |
| | `json_array_add()`, `json_object_add()` | put a node into an array, or into an object under a name |
| | `json_type()`, `json_name()`, `json_first_child()`, `json_next()` | tell what a node is and what it is called, and walk through a tree |
| | `json_count()` | counts the elements of an array, the members of an object, or the numbers of one node |
| | `json_node_to_text()`, `json_node_to_double()`, `json_node_to_int()`, `json_node_to_size()`, `json_node_to_bool()` | read a node's value, or refuse the node |
| | `json_destroy()` | frees a node with everything in it |
| [`json_find.h`](include/json_find.h) | `json_find()`, `json_find_path()`, `json_find_element()` | find a node by its name, its path or its place |
| | `json_find_object()`, `json_find_array()` | find an object or an array by its path |
| [`json_members.h`](include/json_members.h) | `json_read_double()`, `json_read_int()`, `json_read_size()`, `json_read_text()` | read a member with its limits, or say what is wrong with it |
| | `json_read_bool()`, `json_read_array()`, `json_read_object()` | the same for a member without limits |
| | `json_read_numbers()`, `json_read_sizes()` | read a list of numbers into an array of your program |
| | `json_check_members()` | refuses a member that the program doesn't know, or that is there twice |
| | `json_add_double()`, `json_add_int()`, `json_add_size()`, `json_add_text()`, `json_add_bool()` | add a member with its value |
| | `json_add_numbers()`, `json_add_sizes()` | add a whole array of numbers, or of counts and sizes, in one block |
| | `json_add_array()`, `json_add_object()` | add an empty array or object, and give it to fill it |

## How it is built

Each file of `src/` is one part, and each one calls only those above it:

| File | What it does |
|---|---|
| `status_codes.c` | has the sentence of each status |
| `number_limits.c` | tells whether a number is one that a call takes |
| `number_block.c` | makes the node that holds a whole array of numbers |
| `read_node.c` | gives the type, the name, the neighbors and the value of one node |
| `node.c` | creates nodes, puts them into each other, and frees them |
| `add_member.c` | adds a member of each type to an object |
| `find.c` | finds a node in a tree, by its name, its path or its place |
| `error.c` | writes down why a text, a tree or a file is refused, and finds the line and the column |
| `member_reason.c` | writes a reason that names a member |
| `member_call.c` | finds the member that a call reads, and says what is wrong with it |
| `read_member.c` | reads a member with its limits |
| `read_list.c` | reads a member that is a list of numbers, all of them or none |
| `check_members.c` | refuses a member that the program doesn't know, or that is there twice |
| `escape.c` | has the list of the short escapes, such as `\n`; `escape.h` tells which characters are control characters |
| `decoder.c` | refuses a text, and tells its end from a zero byte inside of it |
| `decode_string.c` | reads a string, and makes its real characters of the escapes |
| `decode_number.c` | reads a number |
| `decode_value.c` | reads the values of a text, from the outer one to the inner ones |
| `decode.c` | reads a whole text into a tree |
| `file_error.c` | writes down why libfile could not read or write a file |
| `open.c` | reads a file, and decodes its text |
| `encode_string.c` | writes a string, with its escapes |
| `encode_value.c` | writes the value of each type of node |
| `encode.c` | writes a tree as a text, or says which node has none |
| `save.c` | writes the text of a tree to a file |

So `json_open()` in `open.c` reads the file, and hands its text to `decode.c`. That lets
`decode_value.c` read the one value of the text. For each string it asks `decode_string.c`, for each
number `decode_number.c`, and `node.c` makes the nodes and links them. Where the grammar has no
place for a character, the reading ends there, and `error.c` writes the reason with its line and
column. `json_save()` goes the other way: `encode.c`, `encode_value.c`, `encode_string.c`, and then
the file.

## Upgrading

[UPGRADING.md](UPGRADING.md) says what a program has to change for each new major version.

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests.
3. Open a pull request that says what you changed and why.

What you send in comes under Apache-2.0 too, as section 5 of the license says.

## License

[Apache License 2.0](LICENSE), from version 5.3.0 on. You may use, change and pass on the library,
also in a program that is closed or sold. The license, the copyright lines and [NOTICE](NOTICE) have
to stay with it, and a file that you change has to say so. The versions before stay under the GNU
General Public License v3.0.

To credit the library, name it with its author and its address:

> libjson by Adrián Morelos,
> https://github.com/adrian-tech-enthusiast/libjson

[CITATION.cff](CITATION.cff) has the same for a program that writes a list of references.

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
