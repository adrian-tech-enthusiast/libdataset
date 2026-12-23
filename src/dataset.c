#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include <matrixmath.h>
#include <strutils.h>
#include "../include/dataset.h"

/**
 * What the library assumes about the machine. A compiler that has it otherwise
 * stops here with the message.
 */
_Static_assert(INT_MAX <= SIZE_MAX, "libdataset needs a size_t that holds every int: the size of a collection becomes a number of blocks");

/** {@inheritdoc} */
struct data_entry *data_entry_create(void *value) {
  // Allocate memory for the data entry.
  struct data_entry *entry = allocator_allocate(1, sizeof(*entry));
  if (entry == NULL) {
    // Memory allocation failed.
    return NULL;
  }
  // Initialize the data with the provided value.
  entry->data = value;
  // Initialize the value's destroy function to NULL: the entry frees the
  // value with allocator_free() on destroy.
  entry->destroy_value = NULL;
  // Return the newly created data entry.
  return entry;
}

/** {@inheritdoc} */
struct data_entry *data_entry_create_int(int value) {
  // Allocate memory for the integer value.
  int *data = allocator_allocate(1, sizeof(*data));
  if (data == NULL) {
    // Memory allocation failed.
    return NULL;
  }
  // Set the integer value.
  *data = value;
  // Create a new data entry with the integer value.
  struct data_entry *entry = data_entry_create(data);
  if (entry == NULL) {
    // Data entry creation failed; free the allocated memory.
    allocator_free(data);
    return NULL;
  }
  // Return the newly created data entry.
  return entry;
}

/** {@inheritdoc} */
void data_entry_destroy(struct data_entry *entry) {
  if (entry == NULL) {
    // No action needed if entry is NULL.
    return;
  }
  // Free the memory allocated for the data value.
  if (entry->data != NULL) {
    // The entry's own destroy function frees the value; NULL means the value
    // is a plain block, freed with allocator_free().
    if (entry->destroy_value != NULL) {
      entry->destroy_value(entry->data);
    } else {
      allocator_free(entry->data);
    }
  }
  // Free the memory allocated for the data_entry structure itself.
  allocator_free(entry);
}

/** {@inheritdoc} */
int data_entry_print_int(const struct data_entry *entry) {
  // Without an entry or its value, there is nothing to print.
  if (entry == NULL || entry->data == NULL) {
    return 1;
  }
  // Dereference the value to print it as an integer.
  const int value = *(const int *)entry->data;
  // Print the integer value stored in the data_entry.
  printf("%d", value);
  return 0;
}

/** {@inheritdoc} */
int data_entry_print_string(const struct data_entry *entry) {
  // Without an entry or its value, there is nothing to print.
  if (entry == NULL || entry->data == NULL) {
    return 1;
  }
  // Retrieve the value from the entry, assuming it's a string
  const char *value = entry->data;
  // Print the string value stored in the data_entry.
  printf("'%s'", value);
  return 0;
}

/** {@inheritdoc} */
int data_entry_print_vector(const struct data_entry *entry) {
  // Without an entry or its value, there is nothing to print.
  if (entry == NULL || entry->data == NULL) {
    return 1;
  }
  // Retrieve the value from the entry, assuming it's a vector.
  const struct vector *vector_object = entry->data;
  // Print the vector.
  vector_print(vector_object);
  return 0;
}

/** {@inheritdoc} */
struct data_entries *data_entries_create(int size) {
  // Refuse a negative size before any allocation: the count would become huge
  // as a size_t, and the allocation would fail by luck rather than by a check.
  if (size < 0) {
    return NULL;
  }
  // Allocate memory for the data_entries structure.
  struct data_entries *new_entries = allocator_allocate(1, sizeof(*new_entries));
  if (new_entries == NULL) {
    // Memory allocation failed.
    return NULL;
  }
  // Set the size of the collection.
  new_entries->size = size;
  // An empty collection has no array: liballocator refuses 0 blocks, and that
  // would look like missing memory.
  if (size == 0) {
    new_entries->entries = NULL;
    return new_entries;
  }
  // Allocate memory for the array of pointers to data_entry structures.
  new_entries->entries = allocator_allocate((size_t)size, sizeof(*new_entries->entries));
  if (new_entries->entries == NULL) {
    // Free previously allocated memory if allocation for entries fails.
    allocator_free(new_entries);
    return NULL;
  }
  // Initialize all data_entry pointers to NULL.
  for (int i = 0; i < size; i++) {
    new_entries->entries[i] = NULL;
  }
  // Return the newly created data_entries structure.
  return new_entries;
}

/** {@inheritdoc} */
void data_entries_destroy(struct data_entries *entries) {
  if (entries == NULL) {
    // No action needed if entries is NULL.
    return;
  }
  // Destroy each data_entry in the array.
  for (int i = 0; i < entries->size; i++) {
    if (entries->entries[i] != NULL) {
      data_entry_destroy(entries->entries[i]);
    }
  }
  // Free the memory allocated for the array of data_entry pointers.
  allocator_free(entries->entries);
  // Free the memory allocated for the data_entries structure itself.
  allocator_free(entries);
}

/** {@inheritdoc} */
int data_entries_print(const struct data_entries *entries, int (*print_entry)(const struct data_entry *)) {
  // Without entries or a function that prints one, there is nothing to print.
  if (entries == NULL || print_entry == NULL) {
    return 1;
  }
  // Iterate over each data_entry and print it using the provided print function.
  int printed_entries = 0;
  int status = 0;
  for (int i = 0; i < entries->size; i++) {
    if (entries->entries[i] != NULL) {
      // Print a comma and space when an entry was printed before.
      if (printed_entries > 0) {
        printf(", ");
      }
      // Print the current data_entry. The place of one that can't be printed
      // stays empty, and the caller learns it from the status.
      if (print_entry(entries->entries[i]) != 0) {
        status = 1;
      }
      printed_entries++;
    }
  }
  return status;
}

/** {@inheritdoc} */
struct data_row *data_row_create(void) {
  // Allocate memory for the data_row structure.
  struct data_row *row = allocator_allocate(1, sizeof(*row));
  if (row == NULL) {
    // Memory allocation failed.
    return NULL;
  }
  // Initialize the input and output data entries to NULL.
  row->inputs = NULL;
  row->outputs = NULL;
  // Initialize the previous and next pointers to NULL.
  row->previous = NULL;
  row->next = NULL;
  // Return the newly created data_row structure.
  return row;
}

/** {@inheritdoc} */
void data_row_destroy(struct data_row *row) {
  if (row == NULL) {
    // No action needed if row is NULL.
    return;
  }
  // Destroy the input data entries.
  if (row->inputs != NULL) {
    data_entries_destroy(row->inputs);
    row->inputs = NULL;
  }
  // Destroy the output data entries.
  if (row->outputs != NULL) {
    data_entries_destroy(row->outputs);
    row->outputs = NULL;
  }
  // Free the memory allocated for the data_row structure itself.
  allocator_free(row);
}

/** {@inheritdoc} */
struct dataset *dataset_create(void) {
  // Allocate memory for the dataset structure.
  struct dataset *object = allocator_allocate(1, sizeof(*object));
  if (object == NULL) {
    // Memory allocation failed.
    return NULL;
  }
  // Initialize the dataset size to 0.
  object->size = 0;
  // Initialize the iterator to NULL.
  object->iterator = NULL;
  // Initialize the last row pointer to NULL: dataset_append_row() looks for
  // it to attach the first row of the dataset.
  object->last = NULL;
  // Return the newly created dataset structure.
  return object;
}

/** {@inheritdoc} */
void dataset_destroy(struct dataset *data) {
  if (data == NULL) {
    // No action needed if data is NULL.
    return;
  }
  // Iterate through each data_row in the dataset and destroy it.
  struct data_row *current = data->iterator;
  while (current != NULL) {
    struct data_row *next = current->next;
    data_row_destroy(current);
    current = next;
  }
  // Free the memory allocated for the dataset structure itself.
  allocator_free(data);
}

/**
 * Prints one collection of a row between brackets.
 *
 * @param const struct data_entries *entries
 *   The collection. A row may have none, and the brackets stay empty then.
 * @param int (*print_entry)(const struct data_entry *)
 *   The function that prints a single data entry.
 *
 * @return int
 *   0 when every entry was printed, otherwise 1.
 */
static int print_row_entries(const struct data_entries *entries, int (*print_entry)(const struct data_entry *)) {
  int status = 0;
  printf("[");
  if (entries != NULL) {
    status = data_entries_print(entries, print_entry);
  }
  printf("]");
  return status;
}

/** {@inheritdoc} */
int dataset_print(const struct dataset *data, int (*print_entry)(const struct data_entry *)) {
  // Without a dataset or a function that prints an entry, print nothing at all.
  if (data == NULL || print_entry == NULL) {
    return 1;
  }
  // Print a header for the dataset.
  printf("-----------------------------------------------\n");
  // Print the number of rows in the dataset.
  printf("Dataset: # rows %d.\n", data->size);
  // Initialize a pointer to iterate over the rows.
  const struct data_row *current = data->iterator;
  // Initialize a counter for row numbers.
  int row_number = 1;
  int status = 0;
  // Iterate over each row in the dataset.
  while (current != NULL) {
    // Print the current row number.
    printf("Row #%d: ", row_number);
    // Print the input values for the current row.
    printf("Input ");
    if (print_row_entries(current->inputs, print_entry) != 0) {
      status = 1;
    }
    // Print the output values for the current row.
    printf(" - Output ");
    if (print_row_entries(current->outputs, print_entry) != 0) {
      status = 1;
    }
    printf("\n");
    // Move to the next row.
    current = current->next;
    // Increment the row number counter.
    row_number++;
  }
  // Print a footer for the dataset.
  printf("-----------------------------------------------\n");
  return status;
}

/** {@inheritdoc} */
int dataset_append_row(struct dataset *data, struct data_row *row) {
  // Check if the input params are valid.
  if (data == NULL || row == NULL) {
    return -1;
  }
  // Refuse a row that is in a dataset already: it would follow itself, or leave
  // the other rows behind. A row in the middle has neighbours, and the last row
  // is the only one that may have none.
  if (row->previous != NULL || row->next != NULL || row == data->last) {
    return -1;
  }
  // Refuse the row when the count can't grow.
  if (data->size == INT_MAX) {
    return -1;
  }
  if (data->last == NULL) {
    // If the dataset is empty, set the new row as the first row.
    data->iterator = row;
  } else {
    // Link the new row to the current last row.
    data->last->next = row;
    row->previous = data->last;
  }
  // The new row is the last one now.
  data->last = row;
  // Increment the dataset size.
  data->size++;
  // Return a success response.
  return 0;
}

/**
 * Says why an encoder fails.
 *
 * @param int reason
 *   The reason, a value of errno.
 *
 * @return struct data_entries*
 *   NULL, for the encoder to return.
 */
static struct data_entries *fail_encoding(int reason) {
  errno = reason;
  return NULL;
}

/**
 * Finds the index of a token in the tokens array.
 *
 * @param char token
 *   The token to find.
 * @param const char *tokens
 *   The array of tokens.
 * @param int tokens_size
 *   The size of the tokens array.
 *
 * @return int
 *   The index of the token in the tokens array, or -1 if not found.
 */
static int find_token_index(char token, const char *tokens, int tokens_size) {
  // Check for null pointers and invalid size.
  if (tokens == NULL || tokens_size <= 0) {
    // Invalid input.
    return -1;
  }
  // Iterate through the tokens array.
  for (int i = 0; i < tokens_size; i++) {
    if (tokens[i] == token) {
      // Token found at index i.
      return i;
    }
  }
  // Token not found in the array.
  return -1;
}

/**
 * Encodes a string data entry into a collection of integer data entries based on a set of tokens.
 *
 * This function converts each character in the string data entry to its corresponding index
 * in the provided tokens array, creating a new `data_entries` structure that holds the
 * encoded integer values.
 *
 * @param const struct data_entry *entry
 *   The data entry containing the string to be encoded.
 * @param const char *tokens
 *   The array of tokens used for encoding, where each character in the string is mapped to an index.
 * @param int tokens_size
 *   The number of tokens in the tokens array.
 *
 * @return struct data_entries*
 *   A pointer to the newly created `data_entries` structure containing the integer representations
 *   of the string. NULL with the reason in errno when the string is missing or too long,
 *   a character isn't among the tokens, or the memory is missing.
 */
static struct data_entries *data_entry_int_encode(const struct data_entry *entry, const char *tokens, int tokens_size) {
  // Check if the input data entry is NULL or does not contain a value.
  if (entry == NULL || entry->data == NULL) {
    return fail_encoding(EINVAL);
  }
  // Cast the data entry value to a string.
  const char *string_value = entry->data;
  // Keep the string's length in a size_t, the type strlen() returns.
  size_t length = strlen(string_value);
  // The encoded collection holds one entry per character, and a collection's
  // size is an int: refuse a string whose length does not fit an int, before
  // the count converts into a wrong or negative one.
  if (length > (size_t)INT_MAX) {
    return fail_encoding(ERANGE);
  }
  // The length fits an int now: convert it for the collection's size.
  int collection_size = (int)length;
  // Create a new data_entries structure to hold the encoded integer values.
  struct data_entries *encoded_entries = data_entries_create(collection_size);
  if (encoded_entries == NULL) {
    return fail_encoding(ENOMEM);
  }
  // Encode each character in the string.
  for (size_t j = 0; j < length; j++) {
    const int index = find_token_index(string_value[j], tokens, tokens_size);
    // A character outside the tokens has no number.
    if (index < 0) {
      data_entries_destroy(encoded_entries);
      return fail_encoding(EINVAL);
    }
    encoded_entries->entries[j] = data_entry_create_int(index);
    if (encoded_entries->entries[j] == NULL) {
      // Memory ran out: destroy the entries created so far.
      data_entries_destroy(encoded_entries);
      return fail_encoding(ENOMEM);
    }
  }
  // Return the populated data_entries structure.
  return encoded_entries;
}

/**
 * Converts an integer data entries to a string data entries.
 *
 * This function assumes that the data entry contains an integer value. It converts this integer
 * to a string representation and returns a new data entry containing the string.
 *
 * @param const struct data_entry *entry
 *   The integer data entry to be converted.
 * @param const char *tokens
 *   The array of tokens used for encoding, where each character in the string is mapped to an index.
 * @param int tokens_size
 *   The number of tokens in the tokens array.
 *
 * @return struct data_entries*
 *   A new data entry containing the string representation of the integer. NULL with the
 *   reason in errno when the integer or the memory is missing.
 */
static struct data_entries *data_entry_string_encode(const struct data_entry *entry, const char *tokens, int tokens_size) {
  // This encoder needs neither the tokens nor their size.
  (void)tokens;
  (void)tokens_size;
  // Check if the input data entry is NULL or if it does not contain a value.
  if (entry == NULL || entry->data == NULL) {
    return fail_encoding(EINVAL);
  }
  // Retrieve the integer value from the data entry.
  const int int_value = *(const int *)entry->data;
  // Convert the integer value to a string representation.
  char *string_value = st_itos(int_value);
  // Every int has a text, so only the memory can be missing.
  if (string_value == NULL) {
    return fail_encoding(ENOMEM);
  }
  // Create a new data_entries structure to hold the encoded string values.
  struct data_entries *encoded_entries = data_entries_create(1);
  if (encoded_entries == NULL) {
    allocator_free(string_value);
    return fail_encoding(ENOMEM);
  }
  // Add the string value to the encoded entries.
  encoded_entries->entries[0] = data_entry_create(string_value);
  if (encoded_entries->entries[0] == NULL) {
    // Memory ran out: the string belongs to no entry, so free it here.
    allocator_free(string_value);
    data_entries_destroy(encoded_entries);
    return fail_encoding(ENOMEM);
  }
  // Return the populated data_entries structure.
  return encoded_entries;
}

/**
 * Destroys the value of a one-hot encoded data entry.
 *
 * This adapter matches the destroy_value signature the data entry uses. The
 * one-hot encoder stores it in the entry, so data_entry_destroy() frees the
 * vector and the items array vector_create() allocated inside it, not only
 * the vector's struct.
 *
 * @param void *value
 *   The value to destroy; the one-hot encoder stores a vector here.
 */
static void data_entry_destroy_vector_value(void *value) {
  // The entry's value is a vector created by vector_create().
  struct vector *vector_value = value;
  // Free the vector and its items with the vector's own destroy function.
  vector_destroy(vector_value);
}

/**
 * Encodes an integer data entry into a one-hot encoded representation.
 *
 * This function creates a new `data_entries` structure where each integer value
 * is transformed into a one-hot encoded vector based on the size of the tokens array.
 *
 * @param const struct data_entry *entry
 *   The data entry containing the integer value to be one-hot encoded.
 * @param const char *tokens
 *   The array of tokens used for encoding (not used in one-hot encoding).
 * @param int tokens_size
 *   The number of tokens in the tokens array, which determines the size of the one-hot vector.
 *
 * @return struct data_entries*
 *   A pointer to the newly created `data_entries` structure containing the one-hot encoded values,
 *   or NULL with the reason in errno when the integer is missing, or has no place among
 *   the tokens, or the memory is missing.
 */
static struct data_entries *data_entry_one_hot_encode(const struct data_entry *entry, const char *tokens, int tokens_size) {
  // One-hot encoding needs the tokens' size but not the tokens themselves.
  (void)tokens;
  // Validate input parameters.
  if (entry == NULL || entry->data == NULL || tokens_size <= 0) {
    return fail_encoding(EINVAL);
  }
  // Cast the data entry value to an integer.
  const int value = *(const int *)entry->data;
  // Ensure the integer value is within the valid range for one-hot encoding.
  if (value < 0 || value >= tokens_size) {
    return fail_encoding(EINVAL);
  }
  // Create a vector to hold the one-hot encoded values.
  struct vector *one_hot_vector = vector_create(tokens_size);
  if (one_hot_vector == NULL) {
    return fail_encoding(ENOMEM);
  }
  // Initialize the vector with the one-hot encoded representation.
  for (int index = 0; index < tokens_size; index++) {
    int encoded_value = (index == value) ? 1 : 0;
    // The result says nothing new: each index is inside the new vector.
    (void)vector_set(one_hot_vector, index, encoded_value);
  }
  // Create a new `data_entries` structure to hold the one-hot encoded vector.
  struct data_entries *encoded_entries = data_entries_create(1);
  if (encoded_entries == NULL) {
    vector_destroy(one_hot_vector);
    return fail_encoding(ENOMEM);
  }
  // Create a new `data_entry` for the vector and add it to the `data_entries` structure.
  encoded_entries->entries[0] = data_entry_create(one_hot_vector);
  if (encoded_entries->entries[0] == NULL) {
    // The vector belongs to no entry yet, so destroy it here.
    data_entries_destroy(encoded_entries);
    vector_destroy(one_hot_vector);
    return fail_encoding(ENOMEM);
  }
  // The entry takes the vector over, so it must free the vector and its items
  // on destroy: point destroy_value at the adapter that calls vector_destroy().
  encoded_entries->entries[0]->destroy_value = data_entry_destroy_vector_value;
  // Return the populated one-hot encoded `data_entries` structure.
  return encoded_entries;
}

/**
 * Allocates memory for an array of data_entries pointers and initializes it.
 *
 * @param int size
 *   The number of entries in the collection.
 *
 * @return struct data_entries**
 *   A pointer to the allocated and initialized entries_collection array, or NULL if allocation fails.
 */
static struct data_entries **data_entries_collection_create(int size) {
  struct data_entries **entries_collection = allocator_allocate((size_t)size, sizeof(*entries_collection));
  if (entries_collection == NULL) {
    // Memory allocation failed.
    return NULL;
  }
  // Initialize all pointers in the array to NULL.
  for (int i = 0; i < size; i++) {
    entries_collection[i] = NULL;
  }
  return entries_collection;
}

/**
 * Frees the memory allocated for the entries_collection array and its contents.
 *
 * @param struct data_entries **entries_collection
 *   The array of data_entries to be destroyed; never NULL.
 * @param int size
 *   The number of entries in the collection.
 */
static void data_entries_collection_destroy(struct data_entries **entries_collection, int size) {
  // Free each data_entries in the array.
  for (int i = 0; i < size; i++) {
    if (entries_collection[i] != NULL) {
      data_entries_destroy(entries_collection[i]);
    }
  }
  // Free the array of pointers itself.
  allocator_free(entries_collection);
}

/**
 * Encodes each entry of a collection into a collection of its own.
 *
 * It stops at the first entry that fails, so that errno keeps the reason.
 *
 * @param const struct data_entries *raw_entries
 *   The raw data entries to be encoded.
 * @param const char *tokens
 *   The array of tokens used for encoding.
 * @param int tokens_size
 *   The size of the tokens array.
 * @param struct data_entries *(*encode_entry)(const struct data_entry *, const char *, int)
 *   The function used to encode individual data entries.
 * @param struct data_entries **entries_collection
 *   Receives the encoded collections, one for each raw entry.
 *
 * @return int
 *   The number of all encoded entries, or -1 with the reason in errno.
 */
static int encode_each_entry(const struct data_entries *raw_entries, const char *tokens, int tokens_size, struct data_entries *(*encode_entry)(const struct data_entry *, const char *, int), struct data_entries **entries_collection) {
  int encoded_entries_size = 0;
  for (int i = 0; i < raw_entries->size; i++) {
    entries_collection[i] = encode_entry(raw_entries->entries[i], tokens, tokens_size);
    if (entries_collection[i] == NULL) {
      return -1;
    }
    // Each part fits an int, but their total may not.
    if (entries_collection[i]->size > INT_MAX - encoded_entries_size) {
      errno = ERANGE;
      return -1;
    }
    encoded_entries_size += entries_collection[i]->size;
  }
  return encoded_entries_size;
}

/**
 * Encodes a data entries by transforming its entries using a provided encoding function.
 *
 * @param const struct data_entries *raw_entries
 *   The raw data entries to be encoded.
 * @param const char *tokens
 *   The array of tokens used for encoding.
 * @param int tokens_size
 *   The size of the tokens array.
 * @param struct data_entries *(*encode_entry)(const struct data_entry *, const char *, int)
 *   The function used to encode individual data entries.
 *
 * @return struct data_entries*
 *   A new data entries containing the encoded values, or NULL with the reason in errno.
 */
static struct data_entries *data_entries_encode(const struct data_entries *raw_entries, const char *tokens, int tokens_size, struct data_entries *(*encode_entry)(const struct data_entry *, const char *, int)) {
  // Every row needs both collections.
  if (raw_entries == NULL) {
    return fail_encoding(EINVAL);
  }
  // An empty collection stays empty.
  if (raw_entries->size == 0) {
    struct data_entries *empty_entries = data_entries_create(0);
    return (empty_entries == NULL) ? fail_encoding(ENOMEM) : empty_entries;
  }
  // Allocate memory for an array of encoded entries.
  struct data_entries **entries_collection = data_entries_collection_create(raw_entries->size);
  if (entries_collection == NULL) {
    return fail_encoding(ENOMEM);
  }
  const int encoded_entries_size = encode_each_entry(raw_entries, tokens, tokens_size, encode_entry, entries_collection);
  if (encoded_entries_size < 0) {
    // Freeing can change errno, and the reason is there.
    const int reason = errno;
    data_entries_collection_destroy(entries_collection, raw_entries->size);
    return fail_encoding(reason);
  }
  // Create a new data_entries structure for the encoded values.
  struct data_entries *encoded_entries = data_entries_create(encoded_entries_size);
  if (encoded_entries == NULL) {
    data_entries_collection_destroy(entries_collection, raw_entries->size);
    return fail_encoding(ENOMEM);
  }
  // Move the encoded entries over. What is left of each collection is its own
  // array and its structure; destroying it would free the entries too.
  int index = 0;
  for (int j = 0; j < raw_entries->size; j++) {
    for (int k = 0; k < entries_collection[j]->size; k++) {
      encoded_entries->entries[index] = entries_collection[j]->entries[k];
      index++;
    }
    allocator_free(entries_collection[j]->entries);
    allocator_free(entries_collection[j]);
  }
  allocator_free(entries_collection);
  // Return the encoded data_entries structure.
  return encoded_entries;
}

/**
 * Encodes a data row by transforming its data entries using a provided encoding function.
 *
 * @param const struct data_row *raw_row
 *   The raw data row to be encoded.
 * @param const char *tokens
 *   The array of tokens used for encoding.
 * @param int tokens_size
 *   The size of the tokens array.
 * @param struct data_entries *(*encode_entry)(const struct data_entry *, const char *, int)
 *   The function used to encode individual data entries.
 *
 * @return struct data_row*
 *   A new data row containing the encoded values, or NULL with the reason in errno.
 */
static struct data_row *data_row_encode(const struct data_row *raw_row, const char *tokens, int tokens_size, struct data_entries *(*encode_entry)(const struct data_entry *, const char *, int)) {
  // Create a new data_row for the encoded entries.
  struct data_row *encoded_row = data_row_create();
  if (encoded_row == NULL) {
    errno = ENOMEM;
    return NULL;
  }
  // Encode the input data entries, and then the output data entries.
  encoded_row->inputs = data_entries_encode(raw_row->inputs, tokens, tokens_size, encode_entry);
  if (encoded_row->inputs != NULL) {
    encoded_row->outputs = data_entries_encode(raw_row->outputs, tokens, tokens_size, encode_entry);
  }
  if (encoded_row->outputs == NULL) {
    // Freeing can change errno, and the reason is there.
    const int reason = errno;
    data_row_destroy(encoded_row);
    errno = reason;
    return NULL;
  }
  // Return the encoded data_row.
  return encoded_row;
}

/** {@inheritdoc} */
struct dataset *dataset_encode(const struct dataset *raw_dataset, const char *tokens, int tokens_size, struct data_entries *(*encode_entry)(const struct data_entry *, const char *, int)) {
  // Check if the input parameters are NULL or invalid.
  if (raw_dataset == NULL || encode_entry == NULL) {
    errno = EINVAL;
    return NULL;
  }
  // Create a new dataset to hold the encoded rows.
  struct dataset *encoded_dataset = dataset_create();
  if (encoded_dataset == NULL) {
    errno = ENOMEM;
    return NULL;
  }
  // Encode each row, and append it. The new dataset never gets more rows than the
  // raw one has, and a new row is in no other dataset, so no row is refused.
  const struct data_row *current = raw_dataset->iterator;
  while (current != NULL) {
    struct data_row *encoded_row = data_row_encode(current, tokens, tokens_size, encode_entry);
    if (encoded_row == NULL) {
      // Freeing can change errno, and the reason is there.
      const int reason = errno;
      dataset_destroy(encoded_dataset);
      errno = reason;
      return NULL;
    }
    (void)dataset_append_row(encoded_dataset, encoded_row);
    // Move cursor to the next row in the dataset.
    current = current->next;
  }
  // Return the new dataset containing the encoded rows.
  return encoded_dataset;
}

/** {@inheritdoc} */
struct dataset *dataset_int_encode(const struct dataset *string_dataset, const char *tokens, int tokens_size) {
  // Encode the dataset using the integer encoding function.
  return dataset_encode(string_dataset, tokens, tokens_size, data_entry_int_encode);
}

/** {@inheritdoc} */
struct dataset *dataset_string_encode(const struct dataset *int_dataset) {
  // Return the new dataset containing the encoded string representations.
  return dataset_encode(int_dataset, NULL, 0, data_entry_string_encode);
}

/** {@inheritdoc} */
struct dataset *dataset_one_hot_encode(const struct dataset *int_encoded_dataset, int tokens_size) {
  // Encode the dataset using the one-hot encoding function.
  return dataset_encode(int_encoded_dataset, NULL, tokens_size, data_entry_one_hot_encode);
}
