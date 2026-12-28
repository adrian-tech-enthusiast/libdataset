# libdataset

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libdataset/actions/workflows/unit-tests.yml) |

A C library that holds the examples a model learns from: rows of inputs with their outputs, and the
steps that turn numbers into texts, texts into tokens, and tokens into one-hot vectors.

## Features

- **Values that know their kind:** an entry holds an integer, a text, a vector, or a value of your
  own. A step that gets another kind refuses it, instead of reading a text as a number.
- **Three steps, and your own:** `dataset_numbers_to_texts()`, `dataset_texts_to_tokens()` and
  `dataset_tokens_to_vectors()` each make a new dataset, and `dataset_encode()` does it with your
  function.
- **Clear ownership:** a dataset has its rows, a row its entries, and an entry its value. Each one
  is in one place only, and `dataset_destroy()` frees all of them.
- **One look at the end:** a function that takes something over destroys it also when it refuses.
  So several calls can follow each other, and nothing is lost when one of them fails.
- **Clear failures:** a step that gives NULL says in `errno` whether the data was wrong or the
  memory was missing. The next step refuses this NULL with a reason of its own, so look at `errno`
  before it.
- **Printing:** `dataset_print()` shows every row. Only the functions whose names say so print
  something.

## Requirements

You need a C compiler, such as `gcc` or `clang`. These libraries come first:

| Library | Version | What it does here |
|---|---|---|
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [3.2.1](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v3.2.1) or later | gives the memory, and lets your program replace where it comes from |
| [libmatrixmath](https://github.com/adrian-tech-enthusiast/libmatrixmath#installation) | [4.1.1](https://github.com/adrian-tech-enthusiast/libmatrixmath/releases/tag/v4.1.1) or later | gives the vectors |
| [libstr](https://github.com/adrian-tech-enthusiast/libstr#installation) | [5.6.1](https://github.com/adrian-tech-enthusiast/libstr/releases/tag/v5.6.1) or later | writes numbers as texts, and copies texts |

The build also needs this one, which is only a header. `.github/build.sh` fetches it. A program that
uses libdataset doesn't need it:

| Library | Version | What it does here |
|---|---|---|
| [libnum](https://github.com/adrian-tech-enthusiast/libnum#installation) | [1.5.0](https://github.com/adrian-tech-enthusiast/libnum/releases/tag/v1.5.0) or later | answers small questions about numbers |

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libdataset/releases). These commands
install version 3.0.2:

1. Download the library and its header:

   ```bash
   VERSION=v3.0.2
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libdataset/releases/download/$VERSION/libdataset.so -o /usr/local/lib/libdataset.so
   sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libdataset/$VERSION/include/dataset.h -o /usr/local/include/dataset.h
   ```

2. Tell the system where it is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep libdataset.so
   ```

To put the library into your program instead, link `libdataset.a` from the same release, and the
other three after it, in this order:

```bash
gcc -o my_program my_program.c libdataset.a libmatrixmath.a libstr.a liballocator.a -lm
```

To build the library yourself, clone the repository, run `.github/build.sh`, and then
`sudo .github/build.sh install`, which writes to `/usr/local`, or to the folder in `PREFIX`.

## Usage

### Example

It builds a dataset of two additions, encodes it as texts, as tokens and as one-hot vectors, and
prints each step but the last one:

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <dataset.h>

/**
 * Add the row of one addition: two inputs, and their sum as the output.
 *
 * @return int
 *   0 on success, otherwise another number.
 */
static int add_addition(struct dataset *additions, int a, int b) {
  struct data_row *row = data_row_create(2, 1);
  struct data_entries *inputs = data_row_inputs(row);
  struct data_entries *outputs = data_row_outputs(row);
  struct data_entry *first = data_entry_create_int(a);
  struct data_entry *second = data_entry_create_int(b);
  struct data_entry *sum = data_entry_create_int(a + b);

  // What is missing is refused, and what is refused is destroyed. So one look at the end is enough.
  int failure_count = data_entries_set(inputs, 0, first);
  failure_count += data_entries_set(inputs, 1, second);
  failure_count += data_entries_set(outputs, 0, sum);
  failure_count += dataset_add_row(additions, row);
  return failure_count;
}

int main(void) {
  // Two additions: 12 + 30 and 7 + 5.
  struct dataset *additions = dataset_create();
  int failure_count = add_addition(additions, 12, 30);
  failure_count += add_addition(additions, 7, 5);

  // A character's place in the alphabet, from 0, is its token.
  const char alphabet[] = "0123456789";
  int alphabet_size = (int)strlen(alphabet);

  // Each step makes a new dataset. One that gets NULL gives NULL.
  struct dataset *texts = dataset_numbers_to_texts(additions);
  struct dataset *tokens = dataset_texts_to_tokens(texts, alphabet, alphabet_size);
  struct dataset *vectors = dataset_tokens_to_vectors(tokens, alphabet_size);
  int is_encoded = failure_count == 0 && vectors != NULL;
  if (is_encoded != 0) {
    failure_count += dataset_print(additions, data_entry_print);
    failure_count += dataset_print(texts, data_entry_print);
    failure_count += dataset_print(tokens, data_entry_print);

    // The output of the first row starts with a 4.
    const struct data_row *row = dataset_first_row(vectors);
    const struct data_entries *outputs = data_row_outputs(row);
    const struct data_entry *entry = data_entries_get(outputs, 0);
    const struct vector *digit = data_entry_vector(entry);
    printf("Its place 4 holds %.1f, and its place 5 %.1f.\n", digit->items[4], digit->items[5]);
  }

  // Each dataset is the caller's to destroy; NULL is allowed.
  dataset_destroy(vectors);
  dataset_destroy(tokens);
  dataset_destroy(texts);
  dataset_destroy(additions);
  return (is_encoded != 0 && failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints:

```text
-----------------------------------------------
Dataset: # rows 2.
Row #1: Input [12, 30] - Output [42]
Row #2: Input [7, 5] - Output [12]
-----------------------------------------------
-----------------------------------------------
Dataset: # rows 2.
Row #1: Input ['12', '30'] - Output ['42']
Row #2: Input ['7', '5'] - Output ['12']
-----------------------------------------------
-----------------------------------------------
Dataset: # rows 2.
Row #1: Input [1, 2, 3, 0] - Output [4, 2]
Row #2: Input [7, 5] - Output [1, 2]
-----------------------------------------------
Its place 4 holds 1.0, and its place 5 0.0.
```

- **A text becomes as many entries as it has characters,** so the tokens don't say any more where
  one number ends: 1 2 3 0 are the inputs 12 and 30. Give the texts one length, or put a character
  between them that has a token of its own.
- **A character is one byte.** A letter with an accent has two or more in UTF-8, and each one needs
  its place in the alphabet.

### Your own encoder

`dataset_encode()` calls a function of yours for each entry, and the function adds the new entries
to the new row. This one makes two numbers of each one, and prints
`Row #1: Input [3, 2] - Output [1, 4]`:

```c
#include <errno.h>
#include <stdlib.h>

#include <dataset.h>

/**
 * Split a number into its quotient and its rest: with 5 as the context, 17 becomes 3 and 2.
 *
 * @return int
 *   0 on success; another number with the reason in errno.
 */
static int split_number(const struct data_entry *entry, struct data_entries *encoded, void *context) {
  const int *divisor = context;
  const int *number = data_entry_int(entry);
  if (number == NULL) {
    errno = EINVAL;
    return 1;
  }
  struct data_entry *quotient = data_entry_create_int(*number / *divisor);
  struct data_entry *rest = data_entry_create_int(*number % *divisor);

  // Each entry that was refused is destroyed, and errno says why.
  int failure_count = data_entries_add(encoded, quotient);
  failure_count += data_entries_add(encoded, rest);
  return failure_count;
}

int main(void) {
  struct dataset *numbers = dataset_create();
  struct data_row *row = data_row_create(1, 1);
  struct data_entries *inputs = data_row_inputs(row);
  struct data_entries *outputs = data_row_outputs(row);
  struct data_entry *input = data_entry_create_int(17);
  struct data_entry *output = data_entry_create_int(9);
  int failure_count = data_entries_set(inputs, 0, input);
  failure_count += data_entries_set(outputs, 0, output);
  failure_count += dataset_add_row(numbers, row);

  // The library hands the divisor on, and never looks into it.
  int divisor = 5;
  struct dataset *parts = dataset_encode(numbers, split_number, &divisor);
  failure_count += dataset_print(parts, data_entry_print);
  dataset_destroy(parts);
  dataset_destroy(numbers);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

### Compiling

Save an example as `my_program.c`, and link it with the library:

```bash
gcc -o my_program my_program.c -ldataset
```

## API

Each function is described in [`include/dataset.h`](include/dataset.h):

| Function | What it does |
|---|---|
| `dataset_create()`, `dataset_add_row()`, `dataset_destroy()` | make a dataset, add a row, and destroy it with its rows |
| `dataset_size()`, `dataset_first_row()`, `dataset_last_row()` | tell how many rows there are, and lead to them |
| `data_row_create()`, `data_row_destroy()` | make a row with its places, and destroy it |
| `data_row_inputs()`, `data_row_outputs()` | give the two collections of a row |
| `data_row_next()`, `data_row_previous()` | lead to the rows beside a row |
| `data_entries_size()`, `data_entries_get()`, `data_entries_set()` | tell how many places a collection has, and read or fill one |
| `data_entries_add()` | adds a place with an entry to the end of a collection |
| `data_entry_create_int()`, `data_entry_create_text()`, `data_entry_create_vector()`, `data_entry_create()` | make an entry with an integer, a text, a vector, or a value of your own |
| `data_entry_int()`, `data_entry_text()`, `data_entry_vector()`, `data_entry_value()` | give the value of an entry, or NULL when it has another kind |
| `data_entry_destroy()` | destroys an entry, and empties its place |
| `dataset_numbers_to_texts()`, `dataset_texts_to_tokens()`, `dataset_tokens_to_vectors()`, `dataset_encode()` | make a new dataset with the values encoded |
| `dataset_print()`, `data_entries_print()`, `data_entry_print()` | print a dataset, a collection or an entry |

## How it is built

Each file in `src/` is one part, and builds on the parts above it. Only `data_row_destroy()` reaches
further down, because a row leaves its dataset first. `objects.h` shows what is inside the four
types.

| File | What it does |
|---|---|
| `entry.c` | an entry: one value with its kind |
| `entries.c` | a collection: a number of places for entries |
| `row.c` | a row: two collections, its inputs and its outputs |
| `dataset.c` | a dataset: the list of its rows |
| `encode.c` | the way from one dataset to a new one: every entry goes through one function |
| `encoders.c` | the library's own three functions for this way |

So the text `"17"` of a dataset takes this way to its tokens: `dataset_texts_to_tokens()` in
`encoders.c` hands its function to `dataset_encode()` in `encode.c`. That one goes from row to row,
and puts a new row into the new dataset for each. Then it calls the function for each entry, and
hands it the inputs or the outputs of this new row. The function adds what the entry becomes, here
two tokens. `dataset_tokens_to_vectors()` does the same with the tokens, and a function of your own
takes exactly this place.

An entry has its kind and its place in a collection beside its value. A row of two numbers and their
sum takes about 0.15 microseconds to build, 0.25 to become texts, 0.3 to become tokens and 0.4 to
0.6 to become vectors, measured on one computer.

## From version 3 to version 4

Only a program with an encoder of its own changes, and the compiler finds each place. The library
hands the encoder the collection of the new row, so the encoder creates none any more, and can't
give the same one twice:

| Version 3 | Version 4 |
|---|---|
| `struct data_entries* encode(const struct data_entry *entry, void *context)` | `int encode(const struct data_entry *entry, struct data_entries *encoded, void *context)` |
| `data_entries_create(n)`, and `data_entries_set()` for each place | `data_entries_add(encoded, entry)` for each entry |
| gives the collection | gives 0 |
| gives an empty collection, for an entry that becomes nothing | adds nothing, and gives 0 |
| gives NULL, with the reason in `errno` | gives 1, with the reason in `errno`. `data_entries_add()` leaves its own there |
| leaves a place of the collection empty | adds an entry, and calls `data_entry_destroy()` with it: its place stays, and is empty |
| a collection for something else than an encoder | `data_row_inputs()` of a row from `data_row_create(n, 0)`, and `data_row_destroy()` at the end |

An encoder that turns a number into its double was this in version 3:

```text
struct data_entries *encoded = data_entries_create(1);
struct data_entry *twice = data_entry_create_int(2 * *number);
if (data_entries_set(encoded, 0, twice) != 0) {
  data_entries_destroy(encoded);
  return NULL;
}
return encoded;
```

And this is version 4:

```text
struct data_entry *twice = data_entry_create_int(2 * *number);
return data_entries_add(encoded, twice);
```

One answer changes that the compiler doesn't find: a function that makes a new dataset left 0 in
`errno` after a success. Now `errno` stays as it was.

## From version 2 to version 3

The compiler finds every place that changes, but for the last table. The fields of the types can't
be reached any more, and functions take their place:

| Version 2 | Version 3 |
|---|---|
| `data->size`, `data->iterator`, `data->last` | `dataset_size(data)`, `dataset_first_row(data)`, `dataset_last_row(data)` |
| `row->next`, `row->previous` | `data_row_next(row)`, `data_row_previous(row)` |
| `row->inputs`, `row->outputs` | `data_row_inputs(row)`, `data_row_outputs(row)` |
| `entries->size`, `entries->entries[i]` | `data_entries_size(entries)`, `data_entries_get(entries, i)` |
| `entries->entries[i] = entry` | `data_entries_set(entries, i, entry)` |
| `*(int *)entry->data` | `*data_entry_int(entry)`, after a look for NULL |
| `(char *)entry->data`, `(struct vector *)entry->data` | `data_entry_text(entry)`, `data_entry_vector(entry)`; both are `const` |

These functions have other names or arguments:

| Version 2 | Version 3 |
|---|---|
| `data_row_create()`, and `data_entries_create()` for each of its collections | `data_row_create(input_count, output_count)` |
| `dataset_append_row(data, row) == -1` | `dataset_add_row(data, row) != 0`, and the row is destroyed then |
| `data_entry_create(text)`, `data_entry_create(vector)` with a `destroy_value` | `data_entry_create_text(text)`, which copies the text, and `data_entry_create_vector(vector)` |
| `data_entry_create(value)` for a value of your own | `data_entry_create(value, destroy_value)`; with NULL, `allocator_free()` frees it, as before |
| `dataset_string_encode(numbers)` | `dataset_numbers_to_texts(numbers)` |
| `dataset_int_encode(texts, tokens, tokens_size)` | `dataset_texts_to_tokens(texts, alphabet, alphabet_size)` |
| `dataset_one_hot_encode(tokens, tokens_size)` | `dataset_tokens_to_vectors(tokens, alphabet_size)` |
| `dataset_encode(raw, tokens, tokens_size, encode_entry)` | `dataset_encode(raw, encode_entry, context)`, and your function gets the entry and the context |
| `data_entry_print_int`, `data_entry_print_string`, `data_entry_print_vector` | `data_entry_print` for all three |
| the type of a function, written out | `data_entry_encode_function`, `data_entry_print_function`, `data_entry_destroy_value_function` |

A row of an addition needs one look instead of four. This was version 2:

```text
struct data_row *row = data_row_create();
if (row == NULL) {
  return 1;
}
row->inputs = data_entries_create(2);
row->outputs = data_entries_create(1);
if (row->inputs == NULL || row->outputs == NULL) {
  data_row_destroy(row);
  return 1;
}
row->inputs->entries[0] = data_entry_create_int(a);
row->inputs->entries[1] = data_entry_create_int(b);
row->outputs->entries[0] = data_entry_create_int(a + b);
if (row->inputs->entries[0] == NULL || row->inputs->entries[1] == NULL
    || row->outputs->entries[0] == NULL) {
  data_row_destroy(row);
  return 1;
}
if (dataset_append_row(additions, row) != 0) {
  data_row_destroy(row);
  return 1;
}
return 0;
```

And this is version 3:

```text
struct data_row *row = data_row_create(2, 1);
struct data_entries *inputs = data_row_inputs(row);
struct data_entries *outputs = data_row_outputs(row);
struct data_entry *first = data_entry_create_int(a);
struct data_entry *second = data_entry_create_int(b);
struct data_entry *sum = data_entry_create_int(a + b);
int failure_count = data_entries_set(inputs, 0, first);
failure_count += data_entries_set(inputs, 1, second);
failure_count += data_entries_set(outputs, 0, sum);
failure_count += dataset_add_row(additions, row);
return failure_count;
```

**Don't destroy what a call has refused.** Version 2 left a refused row to the caller. Now the call
has destroyed it, and a second time would be one too many.

The compiler doesn't find these calls, which answer otherwise:

| Call | Version 2 | Version 3 |
|---|---|---|
| a step that gets entries of another kind, such as texts in place of numbers | wrong numbers, or a read behind the end of a block | NULL, with `EINVAL` in `errno` |
| `alphabet_size` counts the zero byte at the end, as `sizeof` does | took it, and each vector had a value too many | NULL, with `EINVAL` |
| no alphabet, or a size below 1, for a dataset without rows | gave a dataset without rows | NULL, with `EINVAL` |
| an encoder of your own that gives NULL and leaves `errno` alone | `errno` kept an older reason | `EINVAL` |
| `data_row_destroy()` of a row that a dataset has | the dataset kept the address | the row leaves the dataset first |

Version 3 needs liballocator 3.2.1, libmatrixmath 4.1.1 and libstr 5.6.1 or later.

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
