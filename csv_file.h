#ifndef CSV_FILE_H
#define CSV_FILE_H

#include <stdio.h>

#include "data_abstract.h"

typedef struct csv_file_t {
    char *delimiter;
    unsigned int width;
    llist_t *lines;
    unsigned int ref_count;
} csv_file_t;

typedef void *csv_file_line_t;

csv_file_t *csv_file_create(const char *delimiter, unsigned int width);

csv_file_t *csv_file_incref(csv_file_t *file);

void csv_file_decref(csv_file_t *file);

#define csv_file_delimiter(file) ( (file)->delimiter )

#define csv_file_set_delimiter(file, value) ( (file)->delimiter = (value) )

#define csv_file_width(file) ( (file)->width )

#define csv_file_set_width(file, value) ( (file)->width = (value) )

unsigned int csv_file_linecount(const csv_file_t *file);

csv_file_line_t *csv_file_first_line(const csv_file_t *file);

csv_file_line_t *csv_file_next_line(const csv_file_t *file, csv_file_line_t *line);

csv_file_line_t *csv_file_last_line(const csv_file_t *file);

const char *csv_file_entry(const csv_file_line_t *line, unsigned int entry);

int csv_file_add_line_next(csv_file_t *file, csv_file_line_t *line);

int csv_file_set_entry(csv_file_line_t *line, unsigned int entry, const char *value);

int csv_file_loadf(csv_file_t *file, FILE *input);

int csv_file_dumpf(csv_file_t *file, FILE *output);

#endif
