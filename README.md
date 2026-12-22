## Lib Dataset: A versatile C library for managing and manipulating datasets, perfect for applications involving data processing, machine learning, and data analysis.

Welcome to the C Dataset Library, a powerful and flexible C library designed to manage and manipulate datasets efficiently. Whether you're working on data processing, machine learning, or any form of data analysis, this library provides the tools you need to handle complex data structures with ease.

Equipped with a straightforward API and optimized for performance, it simplifies the process of creating, managing, and processing datasets, making it a valuable asset for both beginners and experienced developers.

### 🎯 Key Features

- **💡 Data Entry Management**: Effortlessly create and manage data entries across various types.
- **⚡ Dataset Operations**: Rapidly insert, delete, and traverse collections of data rows with ease.
- **🔄 Encoding Functions**: Leverage built-in functions for string-to-integer encoding, one-hot encoding, and more.
- **🔍 Printing Capabilities**: Output datasets, data entries, and rows in a readable format—ideal for debugging and analysis.
- **📚 Comprehensive Documentation**: Get up and running quickly with detailed guides and examples.
- **🌍 Open Source & Community-Driven**: Actively maintained with continuous enhancements—your contributions are welcome!

### 🛠 Prerequisites

To use **Lib Dataset**, ensure you have:

- A C compiler (e.g., GCC, Clang)

Additionally, the following libraries should be installed:

1. [**Lib Matrix Math (libmatrixmath)**](https://github.com/adrian-tech-enthusiast/libmatrixmath?tab=readme-ov-file#installation) [v2.0.0](https://github.com/adrian-tech-enthusiast/libmatrixmath/releases/tag/v2.0.0) or later: Powerful tools for vector and matrix manipulation.
2. [**Lib Strutils (libstr)**](https://github.com/adrian-tech-enthusiast/libstr?tab=readme-ov-file#installation) [v2.1.0](https://github.com/adrian-tech-enthusiast/libstr/releases/tag/v2.1.0) or later: Efficient functions for handling character arrays.

### 🚀 Getting Started

Ready to dive in? Clone the **Lib Dataset** repository and follow the installation steps below. Once set up, explore the rich documentation and examples to start integrating this powerful library into your projects.

### ⚙️ Installation

To obtain the most recent stable version of the library, download it from the [official GitHub repository](https://github.com/adrian-tech-enthusiast/libdataset).

First, confirm the latest version available on the [releases page](https://github.com/adrian-tech-enthusiast/libdataset/releases). At the time of writing, the latest stable version is `1.0.2`.

1. Download the `1.0.2` release and save the shared library file at `/usr/local/lib/libdataset.so`:

    ```bash
    sudo curl -L "https://github.com/adrian-tech-enthusiast/libdataset/releases/download/v1.0.2/libdataset.so" -o /usr/local/lib/libdataset.so
    ```

2. Update the system's dynamic loader cache to include the new library:

    ```bash
    sudo ldconfig;
    ```

    Verify the library's availability by running:

    ```bash
    ldconfig -p | grep libdataset
    ```

3. Copy the library header file (`dataset.h`) to a location in your compiler's search path, such as `/usr/include` or `/usr/local/include`:

    ```bash
    sudo curl -L "https://raw.githubusercontent.com/adrian-tech-enthusiast/libdataset/v1.0.2/include/dataset.h" -o /usr/local/include/dataset.h;
    ```

    You can now include the library headers in your C project:

    ```c
    #include <stdio.h>
    #include <dataset.h>
    ```

4. To compile your code with the library, link it during the compilation:

    ```bash
    gcc -o my_program my_program.c -ldataset
    ```

### 📝 Example Usage

This program builds a dataset of two additions, encodes it as text, as numbers and as one-hot vectors, and prints each step:

```c
#include <stdlib.h>
#include <string.h>

#include "dataset.h"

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
  char tokens[] = "0123456789";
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

```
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

### 🤝 Contributions

We'd love for you to contribute to **Lib Dataset**! Whether it's reporting issues, suggesting new features, or submitting pull requests, your input is invaluable.

To contribute:

1. Fork the repository.
2. Create your feature branch (`git checkout -b feature/my-feature`).
3. Commit your changes (`git commit -am 'Add my feature'`).
4. Push to the branch (`git push origin feature/my-feature`).
5. Create a new Pull Request.

### 📄 License

This library is licensed under the `GNU General Public License v3.0`. See the LICENSE file for more details.

### 🙌 Acknowledgments

- Inspired by the need for efficient dataset management in C.
- A big thank you to all contributors and the open-source community for their support and inspiration.
