# libdataset

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libdataset/actions/workflows/unit-tests.yml) |

A C library that holds the examples a model learns from: rows of inputs with their outputs, and the
steps that turn numbers into texts, texts into token numbers, and token numbers into one-hot
vectors.

## Features

- **Rows of any value:** an entry holds an integer, a text or a vector, and a row holds the entries
  of its inputs and its outputs.
- **Encoding:** `dataset_string_encode()`, `dataset_int_encode()` and `dataset_one_hot_encode()`
  each make a new dataset, and `dataset_encode()` does it with your own function.
- **Printing:** `dataset_print()` shows every row, with a function that prints one entry. No other
  function prints anything.
- **Clear ownership:** a dataset owns its rows, and `dataset_destroy()` frees all of them.
- **Clear failures:** an encoder that gives NULL says in `errno` whether the data was wrong or the
  memory was missing.

## Requirements

You need a C compiler, such as `gcc` or `clang`. These libraries come first:

| Library | Version | What it does here |
|---|---|---|
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [1.0.0](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v1.0.0) or later | gives the memory, and lets your program replace where it comes from |
| [libmatrixmath](https://github.com/adrian-tech-enthusiast/libmatrixmath#installation) | [3.0.0](https://github.com/adrian-tech-enthusiast/libmatrixmath/releases/tag/v3.0.0) or later | vectors and matrices |
| [libstr](https://github.com/adrian-tech-enthusiast/libstr#installation) | [4.0.0](https://github.com/adrian-tech-enthusiast/libstr/releases/tag/v4.0.0) or later | reads and builds texts |

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libdataset/releases). These commands
install version 1.0.3:

1. Download the library and its header:

   ```bash
   VERSION=v1.0.3
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libdataset/releases/download/$VERSION/libdataset.so -o /usr/local/lib/libdataset.so
   sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libdataset/$VERSION/include/dataset.h -o /usr/local/include/dataset.h
   ```

2. Tell the system where it is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep libdataset.so
   ```

To put the library into your program instead, link `libdataset.a` from the same release, and after
it `libmatrixmath.a`, `libstr.a` and `liballocator.a`, in this order. To build both yourself, clone
the repository and run `.github/build.sh install`, which writes to `/usr/local`, or to the folder in
`PREFIX`.

## Usage

### Example

It builds a dataset of two additions, encodes it as text, as numbers and as one-hot vectors, and
prints each step:

```c
#include <stdlib.h>
#include <string.h>

#include <dataset.h>

/**
 * Append the row of one addition: two inputs, and their sum as the output.
 *
 * @return int
 *   0 on success, otherwise 1.
 */
static int append_addition(struct dataset *additions, int a, int b) {
  struct data_row *row = data_row_create();
  if (row == NULL) {
    return 1;
  }
  row->inputs = data_entries_create(2);
  row->outputs = data_entries_create(1);
  if ((row->inputs == NULL) || (row->outputs == NULL)) {
    data_row_destroy(row);
    return 1;
  }
  row->inputs->entries[0] = data_entry_create_int(a);
  row->inputs->entries[1] = data_entry_create_int(b);
  row->outputs->entries[0] = data_entry_create_int(a + b);
  if ((row->inputs->entries[0] == NULL) || (row->inputs->entries[1] == NULL) || (row->outputs->entries[0] == NULL)) {
    data_row_destroy(row);
    return 1;
  }
  // The dataset takes the row: dataset_destroy() frees it.
  if (dataset_append_row(additions, row) != 0) {
    data_row_destroy(row);
    return 1;
  }
  return 0;
}

int main(void) {
  // Two additions: 12 + 30 and 7 + 5.
  struct dataset *additions = dataset_create();
  if (additions == NULL) {
    return EXIT_FAILURE;
  }
  if ((append_addition(additions, 12, 30) != 0) || (append_addition(additions, 7, 5) != 0)) {
    dataset_destroy(additions);
    return EXIT_FAILURE;
  }

  // The characters to encode. A character's place in this list is its number.
  const char tokens[] = "0123456789";
  int tokens_size = (int)strlen(tokens);

  // Each step makes a new dataset. A step whose input is NULL returns NULL,
  // so checking the last one is enough.
  struct dataset *texts = dataset_string_encode(additions);
  struct dataset *numbers = dataset_int_encode(texts, tokens, tokens_size);
  struct dataset *vectors = dataset_one_hot_encode(numbers, tokens_size);
  int exit_code = EXIT_FAILURE;
  if (vectors != NULL) {
    dataset_print(additions, data_entry_print_int);
    dataset_print(texts, data_entry_print_string);
    dataset_print(numbers, data_entry_print_int);
    dataset_print(vectors, data_entry_print_vector);
    exit_code = EXIT_SUCCESS;
  }

  // Each dataset is the caller's to free; NULL is allowed.
  dataset_destroy(vectors);
  dataset_destroy(numbers);
  dataset_destroy(texts);
  dataset_destroy(additions);
  return exit_code;
}
```

It prints these datasets, and then the one-hot vectors:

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
| `dataset_create()`, `dataset_append_row()`, `dataset_destroy()` | make a dataset, add a row, and free it with its rows |
| `data_row_create()`, `data_row_destroy()` | make one row, and free it |
| `data_entries_create()`, `data_entries_destroy()` | make the inputs or the outputs of a row, and free them |
| `data_entry_create()`, `data_entry_create_int()`, `data_entry_destroy()` | make one entry, and free it |
| `dataset_string_encode()`, `dataset_int_encode()`, `dataset_one_hot_encode()`, `dataset_encode()` | make a new dataset with the values encoded |
| `dataset_print()`, `data_entries_print()` | print a dataset or some entries |
| `data_entry_print_int()`, `data_entry_print_string()`, `data_entry_print_vector()` | print one entry |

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
