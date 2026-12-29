# Upgrading libdataset

What a program has to change for each new major version of libdataset, with the newest first.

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
