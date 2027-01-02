# libdataset

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libdataset/actions/workflows/unit-tests.yml) |

A C library that holds the examples a model learns from: rows of inputs with their outputs, and the
steps that turn numbers into texts, texts into tokens, and tokens into one-hot vectors.

## Features

- **Values that know their type:** an entry holds an integer, a text, a vector, or some bytes of
  yours. A step that gets another type refuses it, instead of reading a text as a number.
- **A row with one call:** `dataset_add_ints()` and `dataset_add_texts()` add a whole row, and
  `dataset_row_at()` reaches each row by its number.
- **Nothing to hand over:** an entry has a copy of its value. So everything that you give to the
  library stays yours, but for a row that you built yourself.
- **One look at the end:** a row remembers the first entry that it could not take, and
  `dataset_add_row()` refuses it with the reason.
- **Three steps, and your own:** `dataset_numbers_to_texts()`, `dataset_texts_to_tokens()` and
  `dataset_tokens_to_vectors()` each make a new dataset, and `dataset_encode()` does it with your
  function.
- **One text as a matrix:** `dataset_encode_text()` makes the matrix that a model for sequences
  takes, and `dataset_decode_text()` makes a text of its scores.
- **A series in windows:** `dataset_count_windows()` and `dataset_find_window()` cut a long series
  into windows of one length, counted back from its newest item.
- **Clear failures:** every call that can fail gives a status, and `dataset_status_text()` has a
  sentence for each. A wrong character in a text has a status of its own.
- **Little memory to ask for:** a row takes one block of memory, however many values it has.
- **Writing:** `dataset_write_text()` shows every row on a stream of yours, each on its own line: a
  control character of a text, such as a line break, is shown as a space. The library never prints
  anything by itself.

## Requirements

You need a C compiler, such as `gcc` or `clang`. These libraries come first:

| Library | Version | What it does here |
|---|---|---|
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [4.2.2](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v4.2.2) or later | gives the memory, and lets your program replace where it comes from |
| [libmatrixmath](https://github.com/adrian-tech-enthusiast/libmatrixmath#installation) | [5.1.2](https://github.com/adrian-tech-enthusiast/libmatrixmath/releases/tag/v5.1.2) or later | gives the vectors |
| [libstr](https://github.com/adrian-tech-enthusiast/libstr#installation) | [6.7.0](https://github.com/adrian-tech-enthusiast/libstr/releases/tag/v6.7.0) or later | writes numbers as texts |

The build also needs these two, which are only headers. `.github/build.sh` fetches them. A program
that uses libdataset doesn't need them:

| Library | Version | What it does here |
|---|---|---|
| [libnum](https://github.com/adrian-tech-enthusiast/libnum#installation) | [2.2.0](https://github.com/adrian-tech-enthusiast/libnum/releases/tag/v2.2.0) or later | has the loops over arrays of numbers |
| [libutf8](https://github.com/adrian-tech-enthusiast/libutf8#installation) | [1.1.1](https://github.com/adrian-tech-enthusiast/libutf8/releases/tag/v1.1.1) or later | gives a text without its control characters; libstr uses it too |

Only the tests need [libtest](https://github.com/adrian-tech-enthusiast/libtest) and
[libprng](https://github.com/adrian-tech-enthusiast/libprng), and `.github/build.sh` fetches them.

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libdataset/releases). These commands
install version 5.1.2:

1. Download the library and its four headers:

   ```bash
   VERSION=v5.1.2
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libdataset/releases/download/$VERSION/libdataset.so.5 -o /usr/local/lib/libdataset.so.5
   sudo ln -sf libdataset.so.5 /usr/local/lib/libdataset.so
   for header in dataset dataset_encoders dataset_status_codes dataset_windows; do
     sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libdataset/$VERSION/include/$header.h -o /usr/local/include/$header.h
   done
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

### From numbers to vectors

It builds a dataset of two additions, encodes it as texts, as tokens and as one-hot vectors, and
writes each step but the last one:

```c
#include <stdio.h>
#include <stdlib.h>

#include <dataset_encoders.h>

int main(void) {
  // Two additions: 12 + 30 and 7 + 5. A missing dataset is refused, so its status is enough.
  struct dataset *additions = dataset_create();
  enum dataset_status status = dataset_add_ints(additions, (int[]) {12, 30}, 2, (int[]) {42}, 1);
  if (status == DATASET_OK) {
    status = dataset_add_ints(additions, (int[]) {7, 5}, 2, (int[]) {12}, 1);
  }

  // Each step makes a new dataset. A character's place in the alphabet, from 0, is its token.
  struct dataset *texts = NULL;
  struct dataset *tokens = NULL;
  struct dataset *vectors = NULL;
  if (status == DATASET_OK) {
    status = dataset_numbers_to_texts(additions, &texts);
  }
  if (status == DATASET_OK) {
    status = dataset_texts_to_tokens(texts, "0123456789", &tokens);
  }
  if (status == DATASET_OK) {
    status = dataset_tokens_to_vectors(tokens, &vectors);
  }
  const struct dataset *const steps[] = {additions, texts, tokens};
  for (size_t i = 0; i < 3 && status == DATASET_OK; i++) {
    status = dataset_write_text(steps[i], stdout);
  }
  if (status == DATASET_OK) {
    // The output of the first row starts with a 4.
    const struct data_row *row = dataset_row_at(vectors, 0);
    const struct data_entry *entry = data_row_output_at(row, 0);
    const struct vector *digit = data_entry_vector(entry);
    printf("Its place 4 holds %.1f, and its place 5 %.1f.\n", digit->items[4], digit->items[5]);
  } else {
    const char *reason = dataset_status_text(status);
    fprintf(stderr, "Error: %s\n", reason);
  }

  // Each dataset is the program's to destroy; NULL is allowed.
  dataset_destroy(&vectors);
  dataset_destroy(&tokens);
  dataset_destroy(&texts);
  dataset_destroy(&additions);
  return (status == DATASET_OK) ? EXIT_SUCCESS : EXIT_FAILURE;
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
  its place in the alphabet. No character stands in an alphabet twice.
- **The tokens remember how many classes there are:** as many as the alphabet has characters. For
  tokens that come from your program, such as the numbers of ten kinds of pictures, say it with
  `dataset_set_class_count()`.

### A row with values of several types

A program builds such a row entry by entry, and hands it over:

```c
#include <stdio.h>
#include <stdlib.h>

#include <dataset.h>

/**
 * Where a picture comes from: a value that only this program knows.
 */
struct source {

  /**
   * The page of the book.
   */
  int page;

  /**
   * The line on this page.
   */
  int line;
};

int main(void) {
  // A picture of four points with its source, and the digit that it shows.
  static const double points[] = {0.0, 0.5, 1.0, 0.25};
  const struct source source = {.page = 3, .line = 12};
  struct dataset *pictures = dataset_create();
  struct data_row *row = data_row_create();
  struct data_entries *inputs = data_row_get_inputs(row);
  struct data_entries *outputs = data_row_get_outputs(row);
  data_entries_add_vector(inputs, points, 4);
  data_entries_add_bytes(inputs, &source, sizeof(source));
  data_entries_add_int(outputs, 7);

  // The row remembers an entry that it could not take, so one look at the end is enough.
  enum dataset_status status = dataset_add_row(pictures, &row);
  if (status == DATASET_OK) {
    status = dataset_write_text(pictures, stdout);
    const struct data_row *first_row = dataset_row_at(pictures, 0);
    const struct data_entry *entry = data_row_input_at(first_row, 1);
    const struct source *found = data_entry_bytes(entry, sizeof(*found));
    printf("The picture is on page %d, line %d.\n", found->page, found->line);
  }
  if (status != DATASET_OK) {
    const char *reason = dataset_status_text(status);
    fprintf(stderr, "Error: %s\n", reason);
  }
  dataset_destroy(&pictures);
  return (status == DATASET_OK) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints:

```text
-----------------------------------------------
Dataset: # rows 1.
Row #1: Input [[0.0000000000000, 0.5000000000000, 1.0000000000000, 0.2500000000000], <8 bytes>] - Output [7]
-----------------------------------------------
The picture is on page 3, line 12.
```

- **The library never looks into bytes of yours,** and copies only the bytes themselves. What a
  pointer in them points to stays yours to keep and to free.
- **`data_entry_bytes()` gives NULL for another size,** so a struct that isn't the one that was
  added shows at once in most cases.

### Your own step

`dataset_encode()` calls a function of yours for each entry, and the function adds the new entries
to the new row. This one makes two numbers of each one:

```c
#include <stdio.h>
#include <stdlib.h>

#include <dataset_encoders.h>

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
 * @return enum dataset_status
 *   DATASET_OK, or DATASET_BAD_ARGUMENT for an entry that is no integer.
 */
static enum dataset_status split_number(const struct data_entry *entry, struct data_entries *encoded, void *context) {
  const int *divisor = context;
  const int *number = data_entry_int(entry);
  if (number == NULL) {
    return DATASET_BAD_ARGUMENT;
  }

  // An entry without memory needs no look here: dataset_encode() finds it.
  data_entries_add_int(encoded, *number / *divisor);
  data_entries_add_int(encoded, *number % *divisor);
  return DATASET_OK;
}

int main(void) {
  struct dataset *numbers = dataset_create();
  struct dataset *parts = NULL;
  enum dataset_status status = dataset_add_ints(numbers, (int[]) {17}, 1, (int[]) {9}, 1);

  // The library hands the divisor on, and never looks into it.
  int divisor = 5;
  if (status == DATASET_OK) {
    status = dataset_encode(numbers, split_number, &divisor, &parts);
  }
  if (status == DATASET_OK) {
    status = dataset_write_text(parts, stdout);
  }
  if (status != DATASET_OK) {
    const char *reason = dataset_status_text(status);
    fprintf(stderr, "Error: %s\n", reason);
  }
  dataset_destroy(&parts);
  dataset_destroy(&numbers);
  return (status == DATASET_OK) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints:

```text
-----------------------------------------------
Dataset: # rows 1.
Row #1: Input [3, 2] - Output [1, 4]
-----------------------------------------------
```

### One text as a matrix, and back

A model for sequences takes one text at a time, as a matrix with a row for each character:

```c
#include <stdio.h>
#include <stdlib.h>

#include <allocator.h>
#include <dataset_encoders.h>

int main(void) {
  // A row for each character of "cab", with 1 at its place in the alphabet.
  struct matrix *vectors = NULL;
  char *text = NULL;
  enum dataset_status status = dataset_encode_text("cab", "abc", &vectors);
  if (status == DATASET_OK) {
    enum matrix_status matrix_status = matrix_write_text(vectors, stdout);
    status = (matrix_status == MATRIX_OK) ? DATASET_OK : DATASET_WRITE_FAILED;
  }

  // A model gives scores of the same form. Here the matrix itself goes back.
  if (status == DATASET_OK) {
    status = dataset_decode_text(vectors, "abc", &text);
  }
  if (status == DATASET_OK) {
    printf("\n%s\n", text);
  } else {
    const char *reason = dataset_status_text(status);
    fprintf(stderr, "Error: %s\n", reason);
  }
  allocator_free(text);
  matrix_destroy(&vectors);
  return (status == DATASET_OK) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints:

```text
[
 [ 0.0000000000000  0.0000000000000  1.0000000000000 ]
 [ 1.0000000000000  0.0000000000000  0.0000000000000 ]
 [ 0.0000000000000  1.0000000000000  0.0000000000000 ]
]
cab
```

- **`dataset_decode_text()` takes scores too:** each row gives the character with the largest value.
  Of several equal values, the first one counts.
- **The text is yours,** for `allocator_free()`, and the matrix is for `matrix_destroy()`.

[`examples/read_numbers.c`](https://github.com/adrian-tech-enthusiast/liblstm/blob/v3.0.0/examples/read_numbers.c)
of [liblstm](https://github.com/adrian-tech-enthusiast/liblstm) goes the whole way. A dataset holds
numbers in words, such as `two hundred forty-two...`, with their digits. Each text becomes a matrix,
a small model learns from them, and its answer for a number that it has never seen becomes a text
again: `242`.

### A series in windows

A model that learns from a long series gets it in windows of one length. They are counted back from
the newest item, so only the oldest window can be shorter:

```c
#include <stdio.h>
#include <stdlib.h>

#include <dataset_windows.h>

int main(void) {
  // A series of 10 items, in windows of 4. The newest window is always a full one.
  const struct dataset_windows windows = {.item_count = 10, .window_length = 4};
  size_t count = 0;
  enum dataset_status status = dataset_count_windows(&windows, &count);
  for (size_t i = 0; i < count && status == DATASET_OK; i++) {
    struct dataset_window window;
    status = dataset_find_window(&windows, i, &window);
    if (status == DATASET_OK) {
      printf("Window %zu starts at the item %zu, and has %zu items.\n", i, window.start, window.count);
    }
  }
  if (status != DATASET_OK) {
    const char *reason = dataset_status_text(status);
    fprintf(stderr, "Error: %s\n", reason);
  }
  return (status == DATASET_OK) ? EXIT_SUCCESS : EXIT_FAILURE;
}
```

It prints:

```text
Window 0 starts at the item 0, and has 2 items.
Window 1 starts at the item 2, and has 4 items.
Window 2 starts at the item 6, and has 4 items.
```

To go through the windows in a random order, shuffle their places with
[libnum](https://github.com/adrian-tech-enthusiast/libnum) and
[libprng](https://github.com/adrian-tech-enthusiast/libprng), again before each pass:

```c
num_fill_places(order, count);
enum prng_status shuffle_status = prng_shuffle_sizes(&prng, order, count);
```

### Compiling

Save an example as `my_program.c`, and link it with the library. The one with the matrix also calls
libmatrixmath and liballocator itself, so it names them too:

```bash
gcc -o my_program my_program.c -ldataset -lmatrixmath -lallocator
```

## API

Each function is described in its header. [`include/dataset.h`](include/dataset.h) has the dataset,
its rows and their entries:

| Function | What it does |
|---|---|
| `dataset_create()`, `dataset_destroy()` | make a dataset, and destroy it with its rows |
| `dataset_add_ints()`, `dataset_add_texts()` | add a whole row of integers, or of texts |
| `dataset_add_row()`, `dataset_remove_row()` | add a row that you built, and take one out |
| `dataset_count_rows()`, `dataset_row_at()` | tell how many rows there are, and give one of them |
| `data_row_create()`, `data_row_destroy()` | make a row to fill, and destroy it when no dataset took it |
| `data_row_get_inputs()`, `data_row_get_outputs()` | give the two collections of a row to fill them |
| `data_row_view_inputs()`, `data_row_view_outputs()` | give the two collections of a row to read them |
| `data_row_input_at()`, `data_row_output_at()` | give one input or one output of a row |
| `data_entries_add_int()`, `data_entries_add_text()`, `data_entries_add_vector()`, `data_entries_add_bytes()` | add a copy of a value to a collection |
| `data_entries_count()`, `data_entries_at()` | tell how many entries a collection has, and give one of them |
| `data_entry_int()`, `data_entry_text()`, `data_entry_vector()`, `data_entry_bytes()` | give the value of an entry, or NULL when it has another type |
| `dataset_write_text()`, `data_entries_write_text()`, `data_entry_write_text()` | write a dataset, a collection or an entry to a stream |

[`include/dataset_encoders.h`](include/dataset_encoders.h) has the steps, and includes `dataset.h`:

| Function | What it does |
|---|---|
| `dataset_numbers_to_texts()`, `dataset_texts_to_tokens()`, `dataset_tokens_to_vectors()` | make a new dataset with the values encoded |
| `dataset_set_class_count()`, `dataset_count_classes()` | say and tell how many classes the tokens stand for |
| `dataset_encode()` | makes a new dataset with a function of yours |
| `dataset_encode_text()`, `dataset_decode_text()` | make a matrix of one text, and a text of a matrix |

[`include/dataset_windows.h`](include/dataset_windows.h) has the windows of a series:

| Function | What it does |
|---|---|
| `dataset_count_windows()` | tells how many windows a series has |
| `dataset_find_window()` | gives the first item of a window, and how many it has |

[`include/dataset_status_codes.h`](include/dataset_status_codes.h) has the statuses, and
`dataset_status_text()` gives the sentence for each.

## How it is built

Each file in `src/` is one part, and builds on the parts above it. `objects.h` shows what is inside
the four types.

| File | What it does |
|---|---|
| `status_codes.c` | the sentences for the statuses |
| `entry.c` | an entry: one value with its type |
| `entries.c` | a collection: it grows while a row is built, and is packed at the end |
| `row.c` | a row: two collections, its inputs and its outputs |
| `dataset.c` | a dataset: the list of its rows |
| `alphabet.c` | the token of each character |
| `encode.c` | the way from one dataset to a new one: every entry goes through one function |
| `encoders.c` | the library's own three functions for this way |
| `text_matrix.c` | one text as a matrix, and back |
| `windows.c` | the windows of a series |

**A row has two forms.** While it is built, its entries and their values stand in lists that grow.
When a dataset takes it, the row is packed into one block of memory: the row, its entries, and all
their texts, vectors and bytes behind them. So a dataset of 1,000 rows has 1,000 blocks and a few
more, however many values a row has, and nothing in it ever moves or changes.

**The dataset has one row of its own that it builds again and again.** `dataset_add_ints()` and the
steps fill this draft, pack it, and empty it. Its lists keep their memory, so after the first rows
each new one asks for memory once.

So the text `"17"` of a dataset takes this way to its tokens: `dataset_texts_to_tokens()` in
`encoders.c` hands its function to `dataset_encode()` in `encode.c`. That one goes from row to row,
and calls the function for each entry with the draft of the new dataset. The function adds what the
entry becomes, here two tokens. A function of your own takes exactly this place.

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
