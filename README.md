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
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [2.3.0](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v2.3.0) or later | gives the memory, and lets your program replace where it comes from |
| [libmatrixmath](https://github.com/adrian-tech-enthusiast/libmatrixmath#installation) | [4.0.0](https://github.com/adrian-tech-enthusiast/libmatrixmath/releases/tag/v4.0.0) or later | gives the vectors |
| [libstr](https://github.com/adrian-tech-enthusiast/libstr#installation) | [5.1.0](https://github.com/adrian-tech-enthusiast/libstr/releases/tag/v5.1.0) or later | writes numbers as texts, and copies texts |

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libdataset/releases). These commands
install version 2.0.1:

1. Download the library and its header:

   ```bash
   VERSION=v2.0.1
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

To build both yourself, clone the repository and run `.github/build.sh install`, which writes to
`/usr/local`, or to the folder in `PREFIX`.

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
| `data_entries_create()`, `data_entries_destroy()` | make a collection for your own encoder, and destroy it |
| `data_entry_create_int()`, `data_entry_create_text()`, `data_entry_create_vector()`, `data_entry_create()` | make an entry with an integer, a text, a vector, or a value of your own |
| `data_entry_int()`, `data_entry_text()`, `data_entry_vector()`, `data_entry_value()` | give the value of an entry, or NULL when it has another kind |
| `data_entry_destroy()` | destroys an entry, and empties its place |
| `dataset_numbers_to_texts()`, `dataset_texts_to_tokens()`, `dataset_tokens_to_vectors()`, `dataset_encode()` | make a new dataset with the values encoded |
| `dataset_print()`, `data_entries_print()`, `data_entry_print()` | print a dataset, a collection or an entry |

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
