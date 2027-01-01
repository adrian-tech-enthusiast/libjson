# Upgrading libjson

What a program has to change for each new major version of libjson, with the newest first.

## From version 5 to version 6

Each answer has a type of its own now: a call that can fail in more than one way gives an
`enum json_status`, and a yes or no is a `bool`. Version 6 is linked with liballocator 4, libstr 6
and libfile 4. A program that calls one of them itself finds what changes there on the page
`UPGRADING.md` of each.

**A tree is built without a question after each step.** An array or an object remembers the first
child that it could not take, and `json_encode()` and `json_save()` say what it was:

```diff
-int failure_count = json_array_add(list, json_number(1));
-failure_count += json_array_add(list, json_number(ratio));
-char *text = (failure_count == 0) ? json_encode(list) : NULL;
+json_array_add(list, json_number(1));
+json_array_add(list, json_number(ratio));
+struct json_error error;
+char *text = json_encode(list, &error);
 if (text == NULL) {
-  printf("The list has no text.\n");
+  printf("The list has no text: %s.\n", error.reason);
 }
```

The compiler finds each of these places:

| Version 5 | Version 6 |
|---|---|
| `json_decode(text)`, `json_decode_with_error(text, &error)` | `json_decode(text, NULL)`, `json_decode(text, &error)` |
| `json_open(path)`, `json_open_with_error(path, &error)` | `json_open(path, max_length, &error)`, whose error may be `NULL`. `JSON_NO_LIMIT` takes a file of every size, as before |
| `json_encode(node)`, and then `errno` | `json_encode(node, &error)`, and then `error.status` |
| `(void)json_error_text(&error, text, sizeof(text))` | `json_error_text(&error, text)`, for an array of `JSON_ERROR_TEXT_SIZE` |
| `json_save(node, path)`, and then `errno` | `json_save(node, path, &error)`, and then `error.status` and `error.system_error` |
| the `int` of `json_array_add()` and `json_object_add()` | nothing. See above |
| `json_destroy(node)` | `json_destroy(&node)`, which sets your pointer to `NULL` |
| `json_key(node)` | `json_name(node)` |
| `struct json *child = json_first_child(node)`, and the same for `json_next()` and each call that finds a node | `const struct json *child`. Who wants to change or free a node keeps the pointer that the create function gave |
| `json_node_to_bool(node, &number)` with an `int` | the same with a `bool` |
| `json_find_node(object, name, '\0')`, for one whole name | `json_find(object, name)` |
| `json_find_node(node, path, delimiter)` | `json_find_path(node, path, delimiter)`, which finds nothing with a zero byte as the delimiter |
| `json_find_node_by_index(array, index)` | `json_find_element(array, index)` |
| `json_get_array(node, path)`, `json_get_object(node, path)` | `json_find_array(node, path)`, `json_find_object(node, path)` |
| `json_detach()` | gone. Build the other tree from the start, or read the value and make a new node |

The compiler finds none of these:

- **The text of a number can be shorter.** 3.14 is written as `3.14`, and version 5 wrote
  `3.1400000000000001`. Both give the same number when they are read, to the last bit. So a file
  that version 5 wrote is read as before, but one that is written again can differ from it byte for
  byte. A whole number above 2^53 that has only a few digits before its zeros gets an exponent:
  `4.2417e+16`, and not `42417000000000000`. Up to 2^53 it stands in full, as before.
- **A reason says "name" where it said "key":** `a name in double quotes is expected here`.
- **`json_node_to_double()`, `json_node_to_int()` and `json_node_to_bool()` write in every case.**
  Version 5 left the variable alone when it refused the node, so it kept a usual value of yours. Now
  it holds NaN, `INT_MIN` or `false` then, and the status says why. Ask for the status before you
  take the value.
- **`json_number()` takes a number that isn't finite,** and `json_encode()` and `json_save()` refuse
  the tree with `JSON_NOT_FINITE` and the name of the member. Version 5 gave NULL for it. So
  `json_node_to_double()` can give NaN for a tree that your program built, and never for one that
  was read.
- **A `struct json_error` is written in every case.** After a right text its status is `JSON_OK`,
  and its reason is empty. Version 5 left it as it was.

Nobody has to change this, but most programs get shorter by it: `json_members.h` has a call for each
step of reading settings. `json_read_int(object, "port", 1, 65535, &port, &error)` finds the member,
looks at its type and its limits, and says what is wrong with its name. `json_add_int()` and its
siblings add a member without a node of your own. `json_check_members()` refuses the names that your
program doesn't know.

`json_numbers()` and `json_add_numbers()` put a whole array of numbers into one node, whose type is
the new `JSON_NUMBERS`. Only a tree that your program built with them has one: `json_decode()` makes
a `JSON_ARRAY` as before.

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
