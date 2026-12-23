#ifndef DATASET_H
#define DATASET_H

/**
 * What holds for all functions:
 *
 * - The memory comes from liballocator. What a function gives goes back with the
 *   destroy function of its type, never with free().
 * - Only the functions whose names say so print something, and only the data. A
 *   function that fails says so with what it returns, and its comment names
 *   everything that it refuses.
 */

/**
 * Represents a single data entry in the dataset.
 *
 * This structure is a generic container that can hold any type of data
 * by storing a pointer to it. The actual data type is determined by the
 * context in which the data entry is used. The entry also carries the
 * function that destroys its value, so destroying the entry frees the
 * value's memory too.
 */
struct data_entry {
  /**
   * Pointer to the data stored in the entry. The data can be of any type.
   * data_entry_destroy() frees it, through destroy_value when that is set
   * and with allocator_free() otherwise. The proper casting is the responsibility of
   * the code that accesses the data.
   *
   * @var void *data.
   */
  void *data;

  /**
   * Function that destroys the value when the entry is destroyed, or NULL
   * to free the value with allocator_free().
   *
   * The create functions set it to NULL. An encoder that stores an object
   * with its own destroy function, such as the one-hot encoder's vector,
   * sets it to an adapter for that function, so destroying the entry frees
   * the whole object.
   *
   * @var void (*destroy_value)(void *).
   */
  void (*destroy_value)(void *);
};

/**
 * Represents a collection of data entries.
 *
 * This structure is used to manage a list of data entries, which can be
 * input values, output values, or any other collection of data.
 */
struct data_entries {
  /**
   * The number of data entries in the collection.
   *
   * @var int size.
   */
  int size;

  /**
   * Array of pointers to data entries, or NULL when the size is 0.
   *
   * @var struct data_entry **entries.
   */
  struct data_entry **entries;
};

/**
 * Represents a row in the dataset, containing collections of input and output data entries.
 *
 * A data_row structure typically holds one or more input data entries and
 * corresponding output data entries, which together represent a single
 * record in the dataset.
 */
struct data_row {
  /**
   * Collection of input data entries for this row.
   *
   * @var struct data_entries *inputs.
   */
  struct data_entries *inputs;

  /**
   * Collection of output data entries for this row.
   *
   * @var struct data_entries *outputs.
   */
  struct data_entries *outputs;

  /**
   * Pointer to the previous row in the dataset, used to traverse the dataset in reverse order.
   *
   * @var struct data_row *previous.
   */
  struct data_row *previous;

  /**
   * Pointer to the next row in the dataset, used to traverse the dataset in forward order.
   *
   * @var struct data_row *next.
   */
  struct data_row *next;
};

/**
 * Represents the entire dataset, consisting of multiple rows and metadata.
 *
 * This structure manages a dataset that may contain multiple rows, each with
 * its own input and output data entries. It also includes metadata such as
 * the total number of rows.
 */
struct dataset {
  /**
   * The total number of rows in the dataset.
   *
   * @var int size.
   */
  int size;

  /**
   * Iterator to traverse through the rows of the dataset.
   *
   * @var struct data_row *iterator.
   */
  struct data_row *iterator;

  /**
   * Pointer to the last row in the dataset, used for rapid insertion.
   *
   * This allows new rows to be appended to the dataset efficiently.
   *
   * @var struct data_row *last.
   */
  struct data_row *last;
};

/**
 * Creates a new data entry instance with the given value.
 *
 * The entry sets destroy_value to NULL, so data_entry_destroy() frees the
 * value with allocator_free(). A value of another kind needs its own
 * destroy_value.
 *
 * @param void *value
 *   A pointer to the value to store in the data entry: a block of liballocator,
 *   or NULL for an entry without a value.
 *
 * @return struct data_entry*
 *   A pointer to the newly created data entry, or NULL when the memory is missing.
 *   The value stays the caller's then.
 */
struct data_entry *data_entry_create(void *value);

/**
 * Creates a data entry with an integer value.
 *
 * @param int value
 *   The integer value to store in the data entry.
 *
 * @return struct data_entry*
 *   A pointer to the newly created data entry, or NULL when the memory is missing.
 */
struct data_entry *data_entry_create_int(int value);

/**
 * Destroys a data entry, freeing all allocated memory.
 *
 * The entry frees its value through destroy_value when that is set, and with
 * allocator_free() otherwise, then frees the entry itself.
 *
 * @param struct data_entry *entry
 *   The data entry to be destroyed.
 */
void data_entry_destroy(struct data_entry *entry);

/**
 * Creates a collection of data entries with the specified size.
 *
 * A negative size is refused: the function returns NULL before any
 * allocation. A size of zero creates an empty collection, whose entries array is
 * NULL.
 *
 * @param int size
 *   The number of data entries to create; it must not be negative.
 *
 * @return struct data_entries*
 *   A pointer to the newly created data entries collection, or NULL if the
 *   size is negative or the memory is missing.
 */
struct data_entries *data_entries_create(int size);

/**
 * Destroys a collection of data entries, freeing all allocated memory.
 *
 * This function will iterate over each data entry in the collection,
 * call `data_entry_destroy` to free the individual data entry, and then
 * free the memory allocated for the entries array itself.
 *
 * @param struct data_entries *entries
 *   A pointer to the collection of data entries to be destroyed.
 */
void data_entries_destroy(struct data_entries *entries);

/**
 * Creates a new data row instance.
 *
 * @return struct data_row*
 *   A pointer to the newly created data row, or NULL when the memory is missing.
 */
struct data_row *data_row_create(void);

/**
 * Destroys a data row, freeing all allocated memory.
 *
 * @param struct data_row *row
 *   A pointer to the data row to be destroyed.
 */
void data_row_destroy(struct data_row *row);

/**
 * Creates a new dataset instance.
 *
 * @return struct dataset*
 *   A pointer to the newly created dataset, or NULL when the memory is missing.
 */
struct dataset *dataset_create(void);

/**
 * Destroys a dataset, freeing all allocated memory.
 *
 * @param struct dataset *data
 *   A pointer to the dataset to be destroyed.
 */
void dataset_destroy(struct dataset *data);

/**
 * Appends a new row to the dataset.
 *
 * This function adds a new row to the end of the dataset. It uses the dataset's
 * last to find the current last row quickly, and attaches the row to it.
 *
 * The dataset owns the row from then on. A row can be in one dataset only, and
 * only once: a row that has a previous or a next row, or that is the dataset's
 * last row, is refused. The function can't see that a row is the only one of
 * another dataset, so the caller must not append such a row.
 *
 * @param struct dataset *data
 *   A pointer to the dataset to which the row will be appended.
 * @param struct data_row *row
 *   A pointer to the row to be appended to the dataset.
 *
 * @return int
 *   Returns 0 on success. Returns -1, and changes nothing, if data or row is NULL,
 *   if the row is in a dataset already, or if the dataset has INT_MAX rows.
 */
int dataset_append_row(struct dataset *data, struct data_row *row);

/**
 * Prints the integer value stored in a data entry.
 *
 * This function assumes that the value stored in the data entry is an integer
 * and prints it to the standard output.
 *
 * @param const struct data_entry *entry
 *   A pointer to the data entry containing the integer value to print.
 *
 * @return int
 *   0 on success. 1 when the entry or its value is NULL, and nothing is printed then.
 */
int data_entry_print_int(const struct data_entry *entry);

/**
 * Prints the string value stored in a data entry.
 *
 * This function assumes that the value stored in the data entry is a null-terminated
 * string and prints it to the standard output.
 *
 * @param const struct data_entry *entry
 *   A pointer to the data entry containing the string value to print.
 *
 * @return int
 *   0 on success. 1 when the entry or its value is NULL, and nothing is printed then.
 */
int data_entry_print_string(const struct data_entry *entry);

/**
 * Prints the contents of a vector stored in a data entry.
 *
 * This function assumes that the value stored in the data entry is a `struct vector`
 * and prints the contents of the vector to the standard output.
 *
 * @param const struct data_entry *entry
 *   A pointer to the data entry containing the vector to print.
 *
 * @return int
 *   0 on success. 1 when the entry or its value is NULL, and nothing is printed then.
 */
int data_entry_print_vector(const struct data_entry *entry);

/**
 * Prints the contents of a collection of data entries.
 *
 * This function will iterate over each data entry in the collection and
 * call the provided print function to display the content of each entry.
 * A slot without an entry is left out, and a comma and a space stand between two
 * printed entries. The place of an entry that print_entry refuses stays empty, and
 * the function goes on with the next one.
 *
 * What the output itself refuses shows in ferror(stdout), as after printf(). This
 * holds for all print functions.
 *
 * @param const struct data_entries *entries
 *   A pointer to the collection of data entries to be printed.
 * @param int (*print_entry)(const struct data_entry *)
 *   Function pointer to a function that prints a single data entry. It returns 0
 *   when the entry was printed, otherwise another number.
 *
 * @return int
 *   0 when every entry was printed. 1 when print_entry refused one of them, and also
 *   when a pointer is NULL; nothing is printed then.
 */
int data_entries_print(const struct data_entries *entries, int (*print_entry)(const struct data_entry *));

/**
 * Prints the contents of the dataset in a formatted manner.
 *
 * This function iterates through the dataset and prints each row in the format:
 *
 * Dataset: # rows <size>.
 * Row #<row_index>: Input [<input_1>, <input_2>] - Output [<output>]
 *
 * The brackets of a row without inputs or without outputs stay empty.
 *
 * @param const struct dataset *data
 *   A pointer to the dataset to be printed.
 * @param int (*print_entry)(const struct data_entry *)
 *   Function pointer to a function that prints a data entry, as for
 *   data_entries_print().
 *
 * @return int
 *   0 when every entry was printed. 1 when print_entry refused one of them; the
 *   others are printed. 1 also when a pointer is NULL, and nothing is printed then.
 */
int dataset_print(const struct dataset *data, int (*print_entry)(const struct data_entry *));

/**
 * Encodes each data entry in the given dataset using a specified encoding function,
 * and returns a new dataset with the encoded data.
 *
 * This function creates a new dataset where each row is transformed using the provided
 * `encode_entry` function. The function iterates through each row of the raw dataset,
 * encodes the data entries, and constructs the new encoded dataset.
 *
 * Every row needs its inputs and its outputs. Either may be an empty collection,
 * which stays empty. The same holds for the three encoders below. The raw dataset
 * is never changed.
 *
 * @param const struct dataset *raw_dataset
 *   A pointer to the raw dataset to be encoded.
 * @param const char *tokens
 *   A pointer to the array of tokens used for encoding. This may be NULL if the encoding
 *   function does not require tokens.
 * @param int tokens_size
 *   The size of the tokens array. It should be greater than 0. If tokens is NULL, this parameter
 *   can be set to 0.
 * @param struct data_entries *(*encode_entry)(const struct data_entry *, const char *, int)
 *   A function pointer to the encoding function that transforms individual data entries. This function
 *   should take a data entry, an array of tokens, and the size of the tokens array as input and return
 *   a pointer to the encoded data entries. When it can't encode an entry, it returns NULL and leaves
 *   the reason in errno. The entry it gets can be NULL.
 *
 * @return struct dataset*
 *   A pointer to the newly created dataset containing the encoded data, which
 *   dataset_destroy() frees. NULL with the reason in errno: EINVAL when raw_dataset or
 *   encode_entry is NULL, or a row has no inputs or no outputs; ERANGE when a row
 *   would get more than INT_MAX inputs or outputs; ENOMEM when the memory is missing;
 *   or what encode_entry left there. Encoding stops at the first entry that fails.
 */
struct dataset *dataset_encode(const struct dataset *raw_dataset, const char *tokens, int tokens_size, struct data_entries *(*encode_entry)(const struct data_entry *, const char *, int));

/**
 * Encodes a string dataset into an integer dataset based on a set of tokens
 *
 * This function converts each character in the dataset to its corresponding index
 * in the tokens array. The resulting dataset contains integer representations of
 * the original strings.
 *
 * @param const struct dataset *string_dataset
 *   A pointer to the dataset containing string values to be encoded.
 * @param const char *tokens
 *   A string containing the supported tokens for encoding.
 * @param int tokens_size
 *   The size of the tokens string.
 *
 * @return struct dataset*
 *   A new dataset containing integer representations of the strings. NULL with the
 *   reason in errno, as for dataset_encode(). It is EINVAL too when an entry has no
 *   string, or a character isn't among the tokens; so without tokens, only empty
 *   strings can be encoded.
 */
struct dataset *dataset_int_encode(const struct dataset *string_dataset, const char *tokens, int tokens_size);

/**
 * Converts an integer dataset to a string dataset using predefined tokens.
 *
 * This function processes each data entry in the provided integer dataset,
 * converting the integer values to their corresponding string representations.
 * The conversion is performed by the `data_entry_string_encode` function, which
 * translates an integer data entry into a string data entry. The resulting dataset
 * will contain string representations of the original integers.
 *
 * This function is useful when you need to transform datasets that contain integer
 * values into a more human-readable string format, typically for serialization,
 * display, or logging purposes.
 *
 * @param const struct dataset *int_dataset
 *   A pointer to the dataset containing integer values to be converted to strings.
 *
 * @return struct dataset*
 *   A new dataset containing string representations of the integer values. NULL with
 *   the reason in errno, as for dataset_encode(). It is EINVAL too when an entry has
 *   no integer.
 */
struct dataset *dataset_string_encode(const struct dataset *int_dataset);

/**
 * One-hot encodes an integer dataset based on a set of tokens.
 *
 * This function converts each integer in the dataset to a one-hot encoded vector based
 * on the provided tokens. The resulting dataset contains one-hot encoded representations
 * of the original integers.
 *
 * @param const struct dataset *int_encoded_dataset
 *   A pointer to the dataset containing integer encoded values to be one-hot encoded.
 * @param int tokens_size
 *   The size of the tokens string.
 *
 * @return struct dataset*
 *   A new dataset containing one-hot encoded representations of the integers. NULL
 *   with the reason in errno, as for dataset_encode(). It is EINVAL too when an entry
 *   has no integer, or one below 0 or not below tokens_size.
 */
struct dataset *dataset_one_hot_encode(const struct dataset *int_encoded_dataset, int tokens_size);

#endif // DATASET_H
