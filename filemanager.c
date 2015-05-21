#define _GNU_SOURCE

#include <libgen.h>
#include <stdio.h>
#include <stdlib.h>

#include "filemanager.h"

#include "data_abstract.h"

/***** File Reference Object Definitions *****/

struct fm_fileref_t {
	fm_manager_t *manager;
	union {
		fm_manager_active_p *active_p;
		fm_manager_inactive_p *inactive_p;
	};
	char *path;
	FM_FILE_STATUS status;
	FM_FILE_IOTYPE iotype;
	FILE *stream;
	int accesed;
	size_t ref_count;
};

static void fm_fileref_dtor(void *self_) {
	
	fm_fileref_t *self = (fm_fileref_t *) self_;
	
	if (self != NULL) {
		free(self->path);
		free(self);
	}
	
}

fm_fileref_t *fm_fileref_create(const char *path, FM_FILE_IOTYPE type) {
	
	// Check that NULL was not passed for path
	if (path == NULL) {
		return NULL;
	}
	
	// Allocate storage for the new file reference object
	fm_fileref_t *file = malloc(sizeof(fm_fileref_t));
	if (file == NULL) {
		return NULL;
	}
	
	// Initialize default members
	file->manager = NULL;
	file->status = FM_FILE_CLOSED;
	file->iotype = type;
	file->stream = NULL;
	file->accesed = 0;
	file->ref_count = 1;
	
	// Allocate storage for path & copy the string
	if (asprintf(&file->path, "%s", path) == -1) {
		fm_fileref_dtor(file);
		return NULL;
	}
	
	return file;
}

fm_fileref_t *fm_fileref_incref(fm_fileref_t *file) {
	
	// If file is not NULL, increment its ref_count
	if (file != NULL) {
		file->ref_count++;
	}
	
	return file;
}

void fm_fileref_decref(fm_fileref_t *file) {
	
	// Check that file is not NULL
	if (file == NULL) {
		return;
	}
	
	// Decrement its ref_count and destroy file if ref_count == 0
	if (--file->ref_count == 0) {
		fm_fileref_dtor(file);
	}
}

const char *fm_fileref_path(fm_fileref_t *file) {
	return file->path;
}

const char *fm_fileref_name(fm_fileref_t *file) {
	return basename(file->path);
}

const char *fm_fileref_directory(fm_fileref_t *file) {
	return dirname(file->path);
}

FM_FILE_STATUS fm_fileref_status(fm_fileref_t *file) {
	return file->status;
}

FM_FILE_IOTYPE fm_fileref_iotype(fm_fileref_t *file) {
	return file->iotype;
}

FILE *fm_fileref_stream(fm_fileref_t *file) {
	
	// Check that file is not NULL
	if (file == NULL) {
		return NULL;
	}
	
	// If the file is not currently opened, have the file manager open the file
	if (file->status == FM_FILE_CLOSED) {
		if (fm_manager_make_active(file->manager, file->inactive_p) == -1) {
			return NULL;
		}
	}
	
	// Update the accesed flag and return the file pointer
	file->accesed = 1;
	return file->stream;
}

static int fm_fileref_open_stream(fm_fileref_t *file) {
	
	/*** This function does not check to  see if there is an available file pointer - the file manager object should perform this check ***/
	
	// Check that file is not NULL
	if (file == NULL) {
		return -1;
	}
	
	// Check that the file is not already open
	if (file->status == FM_FILE_OPEN) {
		return -2;
	}
	
	// Create the mode string
	char *mode;
	switch (file->iotype) {
		case FM_FILE_READ:
			mode = "r";
			break;
		case FM_FILE_WRITE:
			mode = "w";
			break;
		case FM_FILE_APPEND:
			mode = "a";
			break;
		default:
			return -1;
	}
	
	// Open the file
	file->stream = fopen(file->path, mode);
	if (file->stream == NULL) {
		return -1;
	}
	
	// Update the file status
	file->status = FM_FILE_OPEN;
	
	return 0;
}

static int fm_fileref_close_stream(fm_fileref_t *file) {
	
	// Check that file is not NULL
	if (file == NULL) {
		return -1;
	}
	
	// Check that file is not already closed or that file->stream is not NULL
	if (file->status == FM_FILE_CLOSED || file->stream == NULL) {
		return -2;
	}
	
	// Close the file
	if (fclose(file->stream) != 0) {
		return -1;
	}
	
	// Update the file status & clear the accesed flag
	file->status = FM_FILE_CLOSED;
	file->accesed = 0;
	
	return 0;
}


/***** File Manager Object Definitions *****/

struct fm_manager_t {
	size_t maxactive;
	cdllist_t *active;
	dllist_t *inactive;
	fm_manager_active_p *current;
	size_t ref_count;
};

fm_manager_t *fm_manager_create() {
	
	// Allocate storage for the new file manager object
	fm_manager_t *manager = malloc(sizeof(fm_manager_t));
	if (manager == NULL) {
		return NULL;
	}
	
	// Initialize default members
	manager->maxactive = FOPEN_MAX - 3;
	manager->current = NULL;
	manager->ref_count = 1;
	
	// Create a cdllist_t object for active, if unsuccessfull destroy manager and return NULL
	if ((manager->active = cdllist_create(fm_fileref_dtor)) == NULL) {
		free(manager);
		return NULL;
	}
	
	// Create a dllist_t object for inactive, if unsuccessfull destroy manager and return NULL
	if ((manager->inactive = dllist_create(fm_fileref_dtor)) == NULL) {
		cdllist_decref(manager->active);
		free(manager);
		return NULL;
	}
	
	return manager;
}

fm_manager_t *fm_manager_incref(fm_manager_t *manager) {
	
	// If manager is not NULL, increment its ref_count
	if (manager != NULL) {
		manager->ref_count++;
	}
	
	return manager;
}

void fm_manager_decref(fm_manager_t *manager) {
	
	// Check that manager is not NULL
	if (manager == NULL) {
		return;
	}
	
	// Decrement its ref_count and destroy manager if ref_count == 0
	if (--manager->ref_count == 0) {
		cdllist_decref(manager->active);
		dllist_decref(manager->inactive);
		free(manager);
	}
}

size_t fm_manager_maxactive(fm_manager_t *manager) {
	return manager->maxactive;
}

size_t fm_manager_active_size(const fm_manager_t *manager) {
	return cdllist_size(manager->active);
}

fm_manager_active_p *fm_manager_active_first(const fm_manager_t *manager) {
	return (fm_manager_active_p *) cdllist_head(manager->active);
}

fm_manager_active_p *fm_manager_active_next(const fm_manager_active_p *position) {
	return (fm_manager_active_p *) cdllist_next( (cdllist_element_t *) position);
}

fm_manager_active_p *fm_manager_active_prev(const fm_manager_active_p *position) {
	return (fm_manager_active_p *) cdllist_prev( (cdllist_element_t *) position);
}

fm_manager_active_p *fm_manager_active_last(const fm_manager_t *manager) {
	return (fm_manager_active_p *) cdllist_tail(manager->active);
}

int fm_manager_active_ins_next(fm_manager_t *manager, fm_manager_active_p *position, fm_fileref_t *file) {
	
	// Get the size of the unaltered active list
	size_t prev_size = fm_manager_active_size(manager);
	
	// Insert the file into the active list
	cdllist_element_t *element = (cdllist_element_t *) position;
	if(cdllist_ins_next(manager->active, element, file) == -1) {
		return -1;
	}
	
	// If the active list previously was empty, make the new file the current position for the least recently used replacement algorithm
	if (prev_size == 0) {
		manager->current = fm_manager_active_first(manager);
	}
	
	return 0;
}

int fm_manager_active_ins_prev(fm_manager_t *manager, fm_manager_active_p *position, fm_fileref_t *file) {
	
	// Get the size of the unaltered active list
	size_t prev_size = fm_manager_active_size(manager);
	
	// Insert the file into the active list
	cdllist_element_t *element = (cdllist_element_t *) position;
	if (cdllist_ins_prev(manager->active, element, file) == -1) {
		return -1;
	}
	
	// If the active list previously was empty, make the new file the current position for the least recently used replacement algorithm
	if (prev_size == 0) {
		manager->current = fm_manager_active_first(manager);
	}
	
	return 0;
}

int fm_manager_active_remove(fm_manager_t *manager, fm_manager_active_p *position, fm_fileref_t **file) {
	
	// Check to see if position is equal to manager->current
	fm_manager_active_p *update_current = NULL;
	if (position == manager->current) {
		update_current = fm_manager_active_next(position);
	}
	
	// Remove the file from the active list
	cdllist_element_t *element = (cdllist_element_t *) position;
	if(cdllist_remove(manager->active, element, (void **) file) == -1) {
		return -1;
	}
	
	// Check to see if manager->current needs to be updated
	if (fm_manager_active_size(manager) == 0) {
		// The active list is empty, so manager->current needs to be cleared
		manager->current = NULL;
	} else if (update_current != NULL) {
		manager->current = update_current;
	}
	
	return 0;
}

int fm_manager_active_delete(fm_manager_t *manager, fm_manager_active_p *position) {
	
	// Check to see if position is equal to manager->current
	fm_manager_active_p *update_current = NULL;
	if (position == manager->current) {
		update_current = fm_manager_active_next(position);
	}
	
	// Remove the file from the active list
	cdllist_element_t *element = (cdllist_element_t *) position;
	if (cdllist_delete(manager->active, element) == -1) {
		return -1;
	}
	
	// Check to see if manager->current needs to be updated
	if (fm_manager_active_size(manager) == 0) {
		// The active list is empty, so manager->current needs to be cleared
		manager->current = NULL;
	} else if (update_current != NULL) {
		manager->current = update_current;
	}
	
	return 0;
}

fm_fileref_t *fm_manager_active_get_fileref(fm_manager_active_p *position) {
	cdllist_element_t *element = (cdllist_element_t *) position;
	return (fm_fileref_t *) cdllist_data(element);
}

size_t fm_manager_inactive_size(const fm_manager_t *manager) {
	return dllist_size(manager->inactive);
}

fm_manager_inactive_p *fm_manager_inactive_first(const fm_manager_t *manager) {
	return (fm_manager_inactive_p *) dllist_head(manager->inactive);
}

fm_manager_inactive_p *fm_manager_inactive_next(const fm_manager_inactive_p *position) {
	return (fm_manager_inactive_p *) dllist_next( (dllist_element_t *) position);
}

fm_manager_inactive_p *fm_manager_inactive_prev(const fm_manager_inactive_p *position) {
	return (fm_manager_inactive_p *) dllist_prev( (dllist_element_t *) position);
}

fm_manager_inactive_p *fm_manager_inactive_last(const fm_manager_t *manager) {
	return (fm_manager_inactive_p *) dllist_tail(manager->inactive);
}

int fm_manager_inactive_ins_next(fm_manager_t *manager, fm_manager_inactive_p *position, fm_fileref_t *file) {
	dllist_element_t *element = (dllist_element_t *) position;
	return dllist_ins_next(manager->inactive, element, file);
}

int fm_manager_inactive_ins_prev(fm_manager_t *manager, fm_manager_inactive_p *position, fm_fileref_t *file) {
	dllist_element_t *element = (dllist_element_t *) position;
	return dllist_ins_prev(manager->inactive, element, file);
}

int fm_manager_inactive_remove(fm_manager_t *manager, fm_manager_inactive_p* position, fm_fileref_t **file) {
	dllist_element_t *element = (dllist_element_t *) position;
	return dllist_remove(manager->inactive, element, (void **) file);
}

int fm_manager_inactive_delete(fm_manager_t *manager, fm_manager_inactive_p *position) {
	dllist_element_t *element = (dllist_element_t *) position;
	return dllist_delete(manager->inactive, element);
}

fm_fileref_t *fm_manager_inactive_get_fileref(fm_manager_inactive_p *position) {
	dllist_element_t *element = (dllist_element_t *) position;
	return (fm_fileref_t *) dllist_data(element);
}

int fm_manager_make_active(fm_manager_t *manager, fm_manager_inactive_p *position) {
	
	// Check that manager and position are not NULL
	if (manager == NULL || position == NULL) {
		return -1;
	}
	
	// Check if the active list is full, if so move the least recently used file to the inactive list to make room
	if (fm_manager_active_size(manager) == fm_manager_maxactive(manager)) {
		
		// Starting at manager->current, find the least recently used file in the active list
		while (fm_manager_active_get_fileref(manager->current)->accesed != 0) {
			fm_manager_active_get_fileref(manager->current)->accesed = 0;
			manager->current = fm_manager_active_next(manager->current);
		}
		
		// Remove the updated element now pointed to by manager->current from the active list
		fm_fileref_t *removed;
		fm_manager_active_remove(manager, manager->current, &removed);
		
		// Close the stream associated with the removed file
		if (fm_fileref_close_stream(removed) != 0) {
			return -1;
		}
		
		// Add the removed element to the inactive list
		if (fm_manager_inactive_ins_next(manager, fm_manager_inactive_last(manager), removed) == -1) {
			return -1;
		}
	}
	
	// Remove the file from the inactive list
	fm_fileref_t *file;
	if (fm_manager_inactive_remove(manager, position, &file) == -1) {
		return -1;
	}
	
	// Open the file stream
	if (fm_fileref_open_stream(file) != 0) {
		return -1;
	}
	
	// Add the file to the active list
	if (fm_manager_active_ins_next(manager, fm_manager_active_last(manager), file) == -1) {
		return -1;
	}
	
	return 0;
}

int fm_manager_make_inactive(fm_manager_t *manager, fm_manager_active_p *position) {
	
	// Check that the manager and position are not NULL
	if (manager == NULL || position == NULL) {
		return -1;
	}
	
	// Remove the file from the active list
	fm_fileref_t *file;
	if (fm_manager_active_remove(manager, position, &file) == -1) {
		return -1;
	}
	
	// Close the file stream
	if (fm_fileref_close_stream(file) != 0) {
		return -1;
	}
	
	// Add the file to the inactive list
	if (fm_manager_inactive_ins_next(manager, fm_manager_inactive_last(manager), file) == -1) {
		return -1;
	}
	
	return 0;
}

int fm_manager_print_active_list(const fm_manager_t *manager, FILE *output) {
	
	// Check that manager & output are not NULL
	if (manager == NULL || output == NULL) {
		return -1;
	}
	
	// Check if there are no entries in the active list
	if (fm_manager_active_size(manager) == 0) {
		return -1;
	}
	
	// Step through the active list and print the path for each file
	fm_manager_active_p *first = fm_manager_active_first(manager);
	fm_manager_active_p *position = first;
	do {
		fm_fileref_t *file = fm_manager_active_get_fileref(position);
		fprintf(output, "%s\n", file->path);
		
	} while ((position = fm_manager_active_next(position)) != first);
	
	return 0;
}

int fm_manager_print_inactive_list(const fm_manager_t *manager, FILE *output) {
	
	// Check that manager and output are not NULL
	if (manager == NULL || output == NULL) {
		return -1;
	}
	
	// Check if there are no entries in the inactive list
	if (fm_manager_inactive_size(manager) == 0) {
		return -1;
	}
	
	// Step through the inactive list and print the path for each file
	fm_manager_inactive_p *position = fm_manager_inactive_first(manager);
	do {
		fm_fileref_t *file = fm_manager_inactive_get_fileref(position);
		fprintf(output, "%s\n", file->path);
		
	} while ((position = fm_manager_inactive_next(position)));
	
	return 0;
}





