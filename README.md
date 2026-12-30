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
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [3.3.0](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v3.3.0) or later | gives the memory, and lets your program replace where it comes from |
| [libmatrixmath](https://github.com/adrian-tech-enthusiast/libmatrixmath#installation) | [4.3.0](https://github.com/adrian-tech-enthusiast/libmatrixmath/releases/tag/v4.3.0) or later | gives the vectors |
| [libstr](https://github.com/adrian-tech-enthusiast/libstr#installation) | [5.8.0](https://github.com/adrian-tech-enthusiast/libstr/releases/tag/v5.8.0) or later | writes numbers as texts, and copies texts |

The build also needs this one, which is only a header. `.github/build.sh` fetches it. A program that
uses libdataset doesn't need it:

| Library | Version | What it does here |
|---|---|---|
| [libnum](https://github.com/adrian-tech-enthusiast/libnum#installation) | [1.9.0](https://github.com/adrian-tech-enthusiast/libnum/releases/tag/v1.9.0) or later | answers small questions about numbers |

Only the tests need [libtest](https://github.com/adrian-tech-enthusiast/libtest), and
`.github/build.sh` fetches it.

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libdataset/releases). These commands
install version 4.0.1:

1. Download the library and its header:

   ```bash
   VERSION=v4.0.1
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
 * @param struct dataset *additions
 *   Gets the row.
 * @param int a
 *   The first input.
 * @param int b
 *   The second input.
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
to the new row. This one makes two numbers of each one:

```c
#include <errno.h>
#include <stdlib.h>

#include <dataset.h>

/**
 * Split a number into its quotient and its rest: with 5 as the context, 17 becomes 3 and 2.
 *
 * @param const struct data_entry *entry
 *   The number.
 * @param struct data_entries *encoded
 *   Gets the quotient and the rest.
 * @param void *context
 *   The divisor, an int.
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

It prints:

```text
-----------------------------------------------
Dataset: # rows 1.
Row #1: Input [3, 2] - Output [1, 4]
-----------------------------------------------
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

[Apache License 2.0](LICENSE), from version 4.1.0 on. You may use, change and pass on the library,
also in a program that is closed or sold. The license, the copyright lines and [NOTICE](NOTICE) have
to stay with it, and a file that you change has to say so. The versions before stay under the GNU
General Public License v3.0.

To credit the library, name it with its author and its address:

> libdataset by Adrián Morelos,
> https://github.com/adrian-tech-enthusiast/libdataset

[CITATION.cff](CITATION.cff) has the same for a program that writes a list of references.

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
