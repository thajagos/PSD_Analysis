#define _GNU_SOURCE

#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "csv_file.h"

struct csv_file_line {
    llist_t *entries;
};

struct csv_file_line *csv_file_line_ctor() {
    // Allocate storage for the new line structure
    struct csv_file_line *line = malloc(sizeof(struct csv_file_line));
    if (line == NULL) {
        return NULL;
    }
    
    // Create llist_t object for the line structure, return NULL if unsuccessfull
    if ((line->entries = llist_create(free)) == NULL) {
        free(line);
        return NULL;
    }
    
    return line;
}

void csv_file_line_dtor(void *self_) {
    struct csv_file_line *self = (struct csv_file_line *) self_;
    if (self != NULL) {
        if (self->entries) {
            llist_decref(self->entries);
        }
        free(self);
    }
};

csv_file_t *csv_file_create(const char *delimiter, unsigned int width) {
    // Allocate storage for the new csv file object
    csv_file_t *file = malloc(sizeof(csv_file_t));
    if (file == NULL) {
        return NULL;
    }
    
    // Initialize the object with specified/default values
    file->delimiter = NULL;
    file->width = width;
    file->ref_count = 1;
    
    // Copy the delimiter string, return NULL on error
    if(asprintf(&file->delimiter, "%s", delimiter) == -1) {
        free(file);
        return NULL;
    }
    
    // Create llist_t object for lines, if unsuccessful free file and return NULL
    if((file->lines = llist_create(csv_file_line_dtor)) == NULL) {
        free(file->delimiter);
        free(file);
        return NULL;
    }
    
    return file;
}

csv_file_t *csv_file_incref(csv_file_t *file) {
    file->ref_count++;
    return file;
}

void csv_file_decref(csv_file_t *file) {
    assert(file->ref_count > 0);
    if (--file->ref_count == 0) {
        free(file->delimiter);
        llist_decref(file->lines);
        free(file);
    }
}

unsigned int csv_file_linecount(const csv_file_t *file) {
    return llist_size(file->lines);
}

csv_file_line_t *csv_file_first_line(const csv_file_t *file) {
    return (csv_file_line_t *) llist_head(file->lines);
}

csv_file_line_t *csv_file_next_line(const csv_file_t *file, csv_file_line_t *line) {
    return (csv_file_line_t *) llist_next( (llist_element_t *) line);
}

csv_file_line_t *csv_file_last_line(const csv_file_t *file) {
    return (csv_file_line_t *) llist_tail(file->lines);
}

const char *csv_file_entry(const csv_file_line_t *line_, unsigned int entry) {
    struct csv_file_line *line = llist_data( (llist_element_t *) line_);
    
    llist_element_t *position = llist_head(line->entries);
    
    unsigned int count = 0;
    
    const char *retval = NULL;
    
    do {
        if (count == entry) {
            retval = (const char *) llist_data(position);
        }
        count++;
    } while ((position = llist_next(position)));
    
    return retval;
}

int csv_file_add_line_next(csv_file_t *file, csv_file_line_t *line) {
    // Verify that file is not NULL
    if (file == NULL) {
        return -1;
    }
    
    llist_element_t *position = (llist_element_t *) line;
    
    // Create a new line structure & create as many null entries as specified in the width value of file
    struct csv_file_line *new_line = csv_file_line_ctor();
    if (new_line == NULL) {
        return -1;
    }
    unsigned int count = 0;
    while (count < file->width) {
        if (llist_ins_next(new_line->entries, llist_tail(new_line->entries), NULL) == -1) {
            csv_file_line_dtor(line);
            return -1;
        }
        count++;
    }
    assert(llist_size(new_line->entries) = file->width);
    
    return llist_ins_next(file->lines, position, new_line);
}

int csv_file_set_entry(csv_file_line_t *line_, unsigned int entry, const char *value) {
    struct csv_file_line *line = llist_data( (llist_element_t *) line_);
    
    llist_element_t *position = llist_head(line->entries);
    
    unsigned int count = 0;
    
    int result = 0;
    
    do {
        if (count == entry) {
            char *entry_data = NULL;
            asprintf(&entry_data, "%s", value);
            if (entry_data == NULL) {
                result = -1;
            }
            llist_data(position) = entry_data;
        }
        count++;
    } while ((position = llist_next(position)));
    
    return result;
}

int csv_file_loadf(csv_file_t *file, FILE *input) {
    // Check that neither file nor input are NULL
    if (file == NULL || input == NULL) {
        return -1;
    }
    
    // Set up buffer for getline() call
    size_t buffersize = 0;
    char *buffer = NULL;
    
    int result = 0;
    int line_count = 0;
    
    while (getline(&buffer, &buffersize, input) != -1) {
        
        line_count++;
        
        // Check if the first character of the line is a newline, continue to next line if so
        if (*buffer == '\n') {
            continue;
        }
        
        // Create new line structure
        struct csv_file_line *line = csv_file_line_ctor();
        char *entry = NULL;
        
        // Tokenize the line buffer & get each entry
        char *token = strtok(buffer, file->delimiter);
        while (token != NULL) {
            // Check for trailing newline
            char *token_end = token + strlen(token) - 1;
            if (*token_end == '\n') {
                *token_end = '\0';
            }
            
            // Add token to the line structure
            asprintf(&entry, "%s", token);
            llist_ins_next(line->entries, llist_tail(line->entries), entry);
            
            // Set up next token
            token = strtok(NULL, file->delimiter);
        }
        
        // Check that the number of entries in the new line is equal to the width stored in the file object; if they dont' match, destroy the line and break out of the loop
        if (llist_size(line->entries) != file->width) {
            csv_file_line_dtor(line);
            result = -1;
            break;
        }
        
        // Add line to lines in file
        llist_ins_next(file->lines, llist_tail(file->lines), line);
    }
    
    // Cleanup
    free(buffer);
    
    return result;
}

int csv_file_dumpf(csv_file_t *file, FILE *output) {
    // Check that neither file nor input are NULL
    if (file == NULL || output == NULL) {
        return -1;
    }
    
    // Check that the line list is not empty
    if (llist_size(file->lines) == 0) {
        return -1;
    }
    
    llist_element_t *position = llist_head(file->lines);
    
    do {
        struct csv_file_line *line = llist_data(position);
        
        llist_element_t *entry = llist_head(line->entries);
        
        if (entry->data == NULL) {
            return -1;
        }
        
        do {
            fprintf(output, "%s", (char *) entry->data);
            if (llist_next(entry) != NULL) {
                fprintf(output, "%s", file->delimiter);
            }
        } while ((entry = llist_next(entry)));
        
        fprintf(output, "\n");
        
    } while ((position = llist_next(position)));
    
    return 0;
}



