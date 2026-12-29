# Upgrading libjson

What a program has to change for each new major version of libjson, with the newest first.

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
