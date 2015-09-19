#define _GNU_SOURCE

#include <jansson.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parameters.h"

#include "data_abstract.h"


/***** General Parameter Declarations *****/

const char *param_string_for_valuetype(PARAM_VALUE_TYPE valuetype) {
	
	switch (valuetype) {
		case PARAM_VALUE_ERROR: {
			return "PARAM_VALUE_ERROR";
		}
		case PARAM_VALUE_STRING: {
			return "PARAM_VALUE_STRING";
		}
		case PARAM_VALUE_INT: {
			return "PARAM_VALUE_INT";
		}
		case PARAM_VALUE_REAL: {
			return "PARAM_VALUE_REAL";
		}
		case PARAM_VALUE_BOOL: {
			return "PARAM_VALUE_BOOL";
		}
		case PARAM_VALUE_LIST: {
			return "PARAM_VALUE_LIST";
		}
		case PARAM_VALUE_POINTER: {
			return "PARAM_VALUE_POINTER";
		}
		case PARAM_VALUE_TYPECOUNT: {
			return "PARAM_VALUE_TYPECOUNT";
		}
		default: {
			return NULL;
		}
	}
}


/***** Parameter Object Definitions *****/

struct param_t {
	char *key;
	PARAM_VALUE_TYPE type;
	size_t size;
	void *data;
	void (*dtor)(void *data);
	size_t ref_count;
};
 
static void param_dtor(void *self_) {
	
	param_t *self = (param_t *) self_;
	if (self != NULL) {
		free(self->key);
		
		if (self->dtor != NULL) {
			self->dtor(self->data);
		}
		
		free(self);
	}
}

param_t *param_create(const char *key, PARAM_VALUE_TYPE type, void *data, size_t size, void (*dtor)(void *data)) {
	
	// Check  that NULL was not passed as a value for key, data, or dtor
	if (key == NULL || data == NULL || dtor == NULL) {
		return NULL;
	}
	
	// Check that a valid value of type was passed
	if (type <= PARAM_VALUE_ERROR || type >= PARAM_VALUE_TYPECOUNT) {
		return NULL;
	}
	
	// Allocate storage for the new parameter object
	param_t *param = malloc(sizeof(param_t));
	if (param == NULL) {
		return NULL;
	}
	
	// Initialize default members
	param->ref_count = 1;
	
	// Allocate storage for key & copy the string
	if (asprintf(&param->key, "%s", key) == -1) {
		param_dtor(param);
		return NULL;
	}
	
	// If the parameter type is PARAM_VALUE_LIST or PARAM_VALUE_OBJECT, only copy the pointer value, otherwise allocate storage for and copy the data byte for byte
	if (type == PARAM_VALUE_LIST || type == PARAM_VALUE_OBJECT) {
		param->data = data;
	} else {
		if ((param->data = malloc(size)) == NULL) {
			param_dtor(param);
			return NULL;
		}
		if ((memcpy(param->data, data, size)) == NULL) {
			param_dtor(param);
			return NULL;
		}
	}

	// Copy data type, size & the dtor pointer
	param->type = type;
	param->size = size;
	param->dtor = dtor;
	
	return param;
}

param_t *param_incref(param_t *param) {
	
	// Check that param is not NULL
	if (param == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return param
	param->ref_count++;
	return param;
}

void param_decref(param_t *param) {

	// Check that param is not NULL
	if (param == NULL) {
		return;
	}
	
	// Decrement the ref_count and call the destructor if ref_count == 0
	if (--param->ref_count == 0) {
		param_dtor(param);
	}
}

char *param_key(const param_t *param) {
	return param->key;
}

PARAM_VALUE_TYPE param_type(const param_t *param) {
	return param->type;
}

void *param_get_value(const param_t *param) {
	return param->data;
}

char *param_get_string(const param_t *param) {
	
	// Check that param is not NULL
	if (param == NULL) {
		return NULL;
	}
	
	// Check that the parameter is of type PARAM_VALUE_STRING
	if (param_type(param) != PARAM_VALUE_STRING) {
		return NULL;
	}
	
	return (char *) param->data;
}

long long param_get_int(const param_t *param, int *err) {
	
	// Check that param is not NULL
	if (param == NULL) {
		if (err) { *err = -1; }
		return 0;
	}
	
	// Check that the parameter is of type PARAM_VALUE_INT
	if (param_type(param) != PARAM_VALUE_INT) {
		if (err) { *err = -1; }
		return 0;
	}
	
	if (err) { *err = 0; }
	return *(long long *) param->data;
}

double param_get_real(const param_t *param) {
	
	// Check that param is not NULL
	if (param == NULL) {
		return NAN;
	}
	
	// Check that the parameter is of type PARAM_VALUE_REAL
	if (param_type(param) != PARAM_VALUE_REAL) {
		return NAN;
	}
	
	return *(double *) param->data;
}

bool param_get_bool(const param_t *param) {
	
	// Check that param is not NULL
	if (param == NULL) {
		return -1;
	}
	
	// Check that the parameter is of type PARAM_VALUE_BOOL
	if (param_type(param) != PARAM_VALUE_BOOL) {
		return -1;
	}
	
	return *(bool *) param->data;
}

param_list_t *param_get_list(const param_t *param) {
	
	// Check that param is not NULL
	if (param == NULL) {
		return NULL;
	}
	
	// Check that the parameter is of type PARAM_VALUE_LIST
	if (param_type(param) != PARAM_VALUE_LIST) {
		return NULL;
	}
	
	return (param_list_t *) param->data;
}

void *param_get_pointer(const param_t *param) {
	
	// Check that param is not NULL
	if (param == NULL) {
		return NULL;
	}
	
	// Check that the parameter is of type PARAM_VALUE_POINTER
	if (param_type(param) != PARAM_VALUE_POINTER) {
		return NULL;
	}
	
	return *(void **) param->data;
}

void *param_get_object(const param_t *param) {
	
	// Check that param is not NULL
	if (param == NULL) {
		return NULL;
	}
	
	// Check that the parameter is of type PARAM_VALUE_OBJECT
	if (param_type(param) != PARAM_VALUE_OBJECT) {
		return NULL;
	}
	
	return (void *) param->data;
}

int param_set_value(param_t *param, const char *key, PARAM_VALUE_TYPE type, void *data, size_t size, void (*dtor)(void *)) {
	
	// Check that NULL was not passed as a value for key, data or dtor
	if (key == NULL || data == NULL || dtor == NULL) {
		return -1;
	}
	
	// Check that a valid value of type was passed
	if (type <= PARAM_VALUE_ERROR || type >= PARAM_VALUE_TYPECOUNT) {
		return -1;
	}
	
	// Save temporary copy of the pointers & values in param
	param_t param_copy = *param;
	
	// Allocate storage for key & copy the string value
	if (asprintf(&param->key, "%s", key) == -1) {
		*param = param_copy;
		return -1;
	}
	
	// Allocate storage for data & copy byte for byte
	if ((param->data = malloc(size)) == NULL) {
		*param = param_copy;
		return -1;
	}
	if ((memcpy(param->data, data, size)) == NULL) {
		*param = param_copy;
		return -1;
	}
	
	// Copy data type, size & the dtor pointer
	param->type = type;
	param->size = size;
	param->dtor = dtor;
	
	// Free the old data via param_copy
	free(param_copy.key);
	param_copy.dtor(param_copy.data);
	
	return 0;
}

param_t *param_copy(const param_t *param) {
	
	// Check that param is not NULL
	if (param == NULL) {
		return NULL;
	}
	
	// If param is of type PARAM_VALUE_LIST, create a copy of the list before creating the copy of param
	void *data = param->data;
	if (param->type == PARAM_VALUE_LIST) {
		data = (void *) param_list_copy((param_list_t *) data);
	}
	
	// Create the new param object
	param_t *copy = param_create(param->key, param->type, data, param->size, param->dtor);
	
	return copy;
}


/***** Parameter List Object Definitions *****/

struct param_list_t {
	char *type;
	llist_t *parameters;
	size_t ref_count;
};

static void param_list_dtor(void *self) {
	param_decref((param_t *) self);
}

static void param_list_child_list_dtor(void *self) {
	param_list_decref((param_list_t *) self);
}

param_list_t *param_list_create(const char *typename) {
	
	// Allocate storage for the new parameter list object
	param_list_t *list = malloc(sizeof(param_list_t));
	if (list == NULL) {
		return NULL;
	}
	
	// Initialize default members
	list->ref_count = 1;
	
	// If typename is not NULL, allocate storage and copy string value
	if (typename != NULL) {
		if(asprintf(&list->type, "%s", typename) == -1) {
			free(list);
			return NULL;
		}
	}
	
	// Create an llist_t object for parameters, if unsuccessful destroy list and return NULL
	if((list->parameters = llist_create(param_list_dtor)) == NULL) {
		free(list->type);
		free(list);
		return NULL;
	}
	
	return list;
}

param_list_t *param_list_incref(param_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return list
	list->ref_count++;
	return list;
}

void param_list_decref(param_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return;
	}
	
	// Decrement the ref_count and free the list if ref_count == 0
	if (--list->ref_count == 0) {
		free(list->type);
		llist_decref(list->parameters);
		free(list);
	}
}

char *param_list_type(const param_list_t *list) {
	return list->type;
}

size_t param_list_size(const param_list_t *list) {
	return llist_size(list->parameters);
}

param_list_p *param_list_first(const param_list_t *list) {
	return (param_list_p *) llist_head(list->parameters);
}

param_list_p *param_list_next(const param_list_p *position) {
	return (param_list_p *) llist_next( (llist_element_t *) position);
}

param_list_p *param_list_last(const param_list_t *list) {
	return (param_list_p *) llist_tail(list->parameters);
}

int param_list_ins_next(param_list_t *list, param_list_p *position, param_t *param) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_ins_next(list->parameters, element, param);
}

int param_list_rem_next(param_list_t *list, param_list_p *position, param_t **param) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_rem_next(list->parameters, element, (void **) param);
}

int param_list_del_next(param_list_t *list, param_list_p *position) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_del_next(list->parameters, element);
}

param_t *param_list_get_param(const param_list_p *position) {
	llist_element_t *element = (llist_element_t *) position;
	return (param_t *) llist_data(element);
}

param_t *param_list_get_param_for_key(const param_list_t *list, const char *key) {
	
	// Check that NULL was not passed for list or key
	if (list == NULL || key == NULL) {
		return NULL;
	}
	
	// Step through list to search for the parameter with the corresponding key
	param_t *search = NULL;
	param_list_p *position = param_list_first(list);
	do {
		param_t *current = param_list_get_param(position);
		if (strcmp(current->key, key) == 0) {
			search = current;
			break;
		}
	} while ((position = param_list_next(position)));
	
	return search;
}

PARAM_VALUE_TYPE param_list_get_value_type(const param_list_t *list, const char *key) {
	
	// Check that NULL was not passed for list or key
	if (list == NULL || key == NULL) {
		return PARAM_VALUE_ERROR;
	}
	
	// Step through list to search for the parameter with the corresponding key
	PARAM_VALUE_TYPE search = PARAM_VALUE_ERROR;
	param_list_p *position = param_list_first(list);
	do {
		param_t *current = param_list_get_param(position);
		
		if (strcmp(current->key, key) == 0) {
			search = current->type;
			break;
		}
		
	} while ((position = param_list_next(position)));
	
	return search;
}

void *param_list_get_value(const param_list_t *list, const char *key) {
	
	// Check that NULL was not passed for list or key
	if (list == NULL || key == NULL) {
		return NULL;
	}
	
	// Search the list for the parameter corresponding to key
	param_t *search = param_list_get_param_for_key(list, key);
	if (search == NULL) {
		return NULL;
	}
	
	return param_get_value(search);
}

char *param_list_get_string(const param_list_t *list, const char *key) {
	
	// Check that NULL was not passed for list or key
	if (list == NULL || key == NULL) {
		return NULL;
	}
	
	// Search the list for the parameter corresponding to key
	param_t *search = param_list_get_param_for_key(list, key);
	if (search == NULL) {
		return NULL;
	} 
	
	// Check that the parameter is of type PARAM_VALUE_STRING
	if (param_type(search) != PARAM_VALUE_STRING) {
		return NULL;
	}
	
	return (char *) param_get_value(search);
}

long long param_list_get_int(const param_list_t *list, const char *key, int *err) {
	
	// Check that NULL was not passed for list or key
	if (list == NULL || key == NULL) {
		if (err) { *err = -1; }
		return 0;
	}
	
	// Search the list for the parameter corresponding to key
	param_t *search = param_list_get_param_for_key(list, key);
	if (search == NULL) {
		if (err) { *err = -1; }
		return 0;
	}
	
	// Check that the parameter is of type PARAM_VALUE_INT
	if (param_type(search) != PARAM_VALUE_INT) {
		if (err) { *err = -1; }
		return 0;
	}
	
	if (err) { *err = 0; }
	return *(long long *) param_get_value(search);
}

double param_list_get_real(const param_list_t *list, const char *key) {
	
	// Check that NULL was not passed for list or key
	if (list == NULL || key == NULL) {
		return NAN;
	}
	
	// Search the list for the parameter corresponding to key
	param_t *search = param_list_get_param_for_key(list, key);
	if (search == NULL) {
		return NAN;
	} 
	
	// Check that the parameter is of type PARAM_VALUE_REAL
	if (param_type(search) != PARAM_VALUE_REAL) {
		return NAN;
	}
	
	return *(double *) param_get_value(search);
}

bool param_list_get_bool(const param_list_t *list, const char *key) {
	
	// Check that NULL was not passed for list or key
	if (list == NULL || key == NULL) {
		return -1;
	}
	
	// Search the list for the parameter corresponding to key
	param_t *search = param_list_get_param_for_key(list, key);
	if (search == NULL) {
		return -1;
	} 
	
	// Check that the parameter is of type PARAM_VALUE_BOOL
	if (param_type(search) != PARAM_VALUE_BOOL) {
		return -1;
	}
	
	return *(bool *) param_get_value(search);
}

param_list_t *param_list_get_list(const param_list_t *list, const char *key) {
	
	// Check that NULL was not passed for list or key
	if (list == NULL || key == NULL) {
		return NULL;
	}
	
	// Search the list for the parameter corresponding to key
	param_t *search = param_list_get_param_for_key(list, key);
	if (search == NULL) {
		return NULL;
	} 
	
	// Check that the parameter is of type PARAM_VALUE_LIST
	if (param_type(search) != PARAM_VALUE_LIST) {
		return NULL;
	}
	
	return (param_list_t *) param_get_value(search);
}

void *param_list_get_pointer(const param_list_t *list, const char *key, int *err) {
	
	// Check that NULL was not passed for list or key
	if (list == NULL || key == NULL) {
		if (err) { *err = -1; }
		return NULL;
	}
	
	// Search the list for the parameter corresponding to key
	param_t *search = param_list_get_param_for_key(list, key);
	if (search == NULL) {
		if (err) { *err = -1; }
		return NULL;
	}
	
	// Check that the paraneter is of type PARAM_VALUE_POINTER
	if (param_type(search) != PARAM_VALUE_POINTER) {
		if (err) { *err = -1; }
		return NULL;
	}
	
	if (err) { *err = 0; }
	return *(void **) param_get_value(search);
}

void *param_list_get_object(const param_list_t *list, const char *key, int *err) {
	
	// Check that NULL was not passed for list or key
	if (list == NULL || key == NULL) {
		if (err) { *err = -1; }
		return NULL;
	}
	
	// Search the list for the parameter corresponding to key
	param_t *search = param_list_get_param_for_key(list, key);
	if (search == NULL) {
		if (err) { *err = -1; }
		return NULL;
	}
	
	// Check that the paraneter is of type PARAM_VALUE_OBJECT
	if (param_type(search) != PARAM_VALUE_OBJECT) {
		if (err) { *err = -1; }
		return NULL;
	}
	
	if (err) { *err = 0; }
	return (void *) param_get_value(search);
}

int param_list_set_value(param_list_t *list, const char *key, PARAM_VALUE_TYPE type, void *data, size_t size, void (*dtor)(void *self)) {
	
	// Check that NULL was not passed for key, data, or dtor
	if (key == NULL || data == NULL || dtor == NULL) {
		return -1;
	}
	
	// Check that a valid value of type was passed
	if (type <= PARAM_VALUE_ERROR || type >= PARAM_VALUE_TYPECOUNT) {
		return -1;
	}
	
	// Create new parameter object
	param_t *param = param_create(key, type, data, size, dtor);
	
	// Add the parameter to the end of list
	param_list_ins_next(list, param_list_last(list), param);
	
	return 0;
}

param_list_t *param_list_copy(const param_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return NULL;
	}
	
	// Allocate the new parameter list object
	param_list_t *newlist = param_list_create(list->type);
	if (newlist == NULL) {
		return NULL;
	}
	
	// Step through list and copy each parameter to newlist
	param_list_p *position = param_list_first(list);
	do {
		param_t *copy = param_copy(param_list_get_param(position));
		param_list_ins_next(newlist, param_list_last(newlist), copy);
		
	} while ((position = param_list_next(position)));
	
	return newlist;
}

static int param_list_print_values_recursive(const param_list_t *list, FILE *stream, char *padding) {
	
	// Step through list and print each parameter
	param_list_p *position = param_list_first(list);
	do {
		param_t *current = param_list_get_param(position);
		fprintf(stream, "%s%s: ", padding, current->key);
		
		// If current->type is PARAM_VALUE_LIST, call the recursive function for its child, otherwise print the value stored in it
		switch (current->type) {
			case PARAM_VALUE_STRING: {
				fprintf(stream, "%s\n", (char *) current->data);
				break;
			}
			
			case PARAM_VALUE_INT: {
				fprintf(stream, "%lld\n", *(long long *) current->data);
				break;
			}
			
			case PARAM_VALUE_REAL: {
				fprintf(stream, "%.10e\n", *(double *) current->data);
				break;
			}
			
			case PARAM_VALUE_BOOL: {
				fprintf(stream, "%s\n", current->data ? "true" : "false");
				break;
			}
			
			case PARAM_VALUE_LIST: {
				fprintf(stream, "\n");
				char *newpadding;
				asprintf(&newpadding, "  %s", padding);
				param_list_print_values_recursive((param_list_t *) current->data, stream, newpadding);
				free(newpadding);
				break;
			}
			
			case PARAM_VALUE_POINTER:
			case PARAM_VALUE_OBJECT: {
				fprintf(stream, "%p\n", * (void **) current->data);
				break;
			}
			
			default: {
				fprintf(stream, "Error: Invalid PARAM_VALUE_TYPE!\n");
				return -1;
			}
		}
		
	} while ((position = param_list_next(position)));
	
	return 0;
}

int param_list_print_values(const param_list_t *list, FILE *stream) {
	
	// Check that list and stream are not NULL
	if (list == NULL || stream == NULL) {
		return -1;
	}
	
	return param_list_print_values_recursive(list, stream, "");
}


/***** Parameter Type Object Definitions *****/

struct param_list_type_kvp {
	char *key;
	PARAM_VALUE_TYPE type;
};

struct param_list_type_kvp_parent {
	char *key;
	PARAM_VALUE_TYPE type;
	param_list_type_t *child;
};

struct param_list_type_t {
	char *name;
	llist_t *kvpairs;
	size_t ref_count;
};

static void param_list_type_kvp_dtor(void *self_) {
	struct param_list_type_kvp *self = (struct param_list_type_kvp *) self_;
	if (self != NULL) {
		free(self->key);
		if (self->type == PARAM_VALUE_LIST) {
			param_list_type_decref(((struct param_list_type_kvp_parent *) self)->child);
		}
		free(self);
	}
}

static void param_list_type_dtor(void *self_) {
	param_list_type_t *self = (param_list_type_t *) self_;
	if (self != NULL) {
		free(self->name);
		if(self->kvpairs) {
			llist_decref(self->kvpairs);
		}
		free(self);
	}
}

param_list_type_t *param_list_type_create(const char *name) {
	
	// Check that NULL was not passed as a value for name
	if (name == NULL) {
		return NULL;
	}
	
	// Allocate storage for new type
	param_list_type_t *type = malloc(sizeof(param_list_type_t));
	if (type == NULL) {
		return NULL;
	}
	
	// Initialize default members
	type->ref_count = 1;
	
	// Allocate storage for name & copy the string
	if (asprintf(&type->name, "%s", name) == -1) {
		param_list_type_dtor(type);
		return NULL;
	}
	
	// Create an llist_t object for kvpairs, if unsuccessfull destroy type and return NULL
	if ((type->kvpairs = llist_create(param_list_type_kvp_dtor)) == NULL) {
		param_list_type_dtor(type);
		return NULL;
	}
	
	return type;
}

param_list_type_t *param_list_type_incref(param_list_type_t *type) {

	// Check that type is not NULL
	if (type == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return type
	type->ref_count++;
	return type;
}

void param_list_type_decref(param_list_type_t *type) {
	
	// Check that type is not NULL
	if (type == NULL) {
		return;
	}
	
	// Decrement the ref_count and call the destructor if ref_count == 0
	if (--type->ref_count == 0) {
		param_list_type_dtor(type);
	}
}

const char *param_list_type_name(const param_list_type_t *type) {
	return type->name;
}

size_t param_list_type_size(const param_list_type_t *type) {
	return llist_size(type->kvpairs);
}

param_list_type_p *param_list_type_first(const param_list_type_t *type) {
	return (param_list_type_p *) llist_head(type->kvpairs);
}

param_list_type_p *param_list_type_next(const param_list_type_p *position) {
	return (param_list_type_p *) llist_next( (llist_element_t *) position);
}

param_list_type_p *param_list_type_last(const param_list_type_t *type) {
	return (param_list_type_p *) llist_tail(type->kvpairs);
}

int param_list_type_ins_next(param_list_type_t *type, param_list_type_p *position, param_list_type_kvp *kvp) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_ins_next(type->kvpairs, element, kvp);
}

int param_list_type_rem_next(param_list_type_t *type, param_list_type_p *position, param_list_type_kvp **kvp) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_rem_next(type->kvpairs, element, (void **) kvp);
}

int param_list_type_del_next(param_list_type_t *type, param_list_type_p *position, param_list_type_kvp *kvp) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_del_next(type->kvpairs, element);
}

param_list_type_kvp *param_list_type_get_kvp(const param_list_type_p *position) {
	llist_element_t *element = (llist_element_t *) position;
	return (param_list_type_kvp *) llist_data(element);
}

param_list_type_kvp *param_list_type_get_kvp_for_key(const param_list_type_t *type, const char *key) {
	
	// Check that NULL was not passed for type or key
	if (type == NULL || key == NULL) {
		return NULL;
	}
	
	// Step through type to search for the kvp with the corresponding key
	param_list_type_kvp *search = NULL;
	param_list_type_p *position = param_list_type_first(type);
	do {
		param_list_type_kvp *current = param_list_type_get_kvp(position);
		if (strcmp(current->key, key) == 0) {
			search = current;
			break;
		}
	} while ((position = param_list_type_next(position)));
	
	return search;
}

int param_list_type_kvp_set_key(param_list_type_kvp *kvp, const char *key) {
	
	// Check that kvp & key are not NULL
	if (kvp == NULL || key == NULL) {
		return -1;
	}
	
	// Create a copy of the key string
	char *newkey;
	if (asprintf(&newkey, "%s", key) == -1) {
		return -1;
	}
	
	// Free the old key and update is value
	free(kvp->key);
	kvp->key = newkey;
	
	return 0;
}

int param_list_type_kvp_set_valuetype(param_list_type_kvp *kvp, PARAM_VALUE_TYPE valuetype) {
	
	// Check that kvp is not NULL
	if (kvp == NULL) {
		return -1;
	}
	
	// Update the valuetype
	kvp->type = valuetype;
	
	return 0;
}

const char *param_list_type_get_key(const param_list_type_p *position) {
	
	// Check that position is not NULL
	if (position == NULL) {
		return NULL;
	}
	
	// Retrieve the string for the kvp at position
	return param_list_type_get_kvp(position)->key;
}

PARAM_VALUE_TYPE param_list_type_get_valuetype(const param_list_type_p *position) {
	
	// Check that position is not NULL
	if (position == NULL) {
		return PARAM_VALUE_ERROR;
	}
	
	// Retrieve the valuetype for the kvp at position
	return param_list_type_get_kvp(position)->type;
}

int param_list_type_add_kvp(param_list_type_t *type, const char *key, PARAM_VALUE_TYPE valuetype, param_list_type_t *childtype) {
	
	// Check that type and key are not NULL
	if (type == NULL || key == NULL) {
		return -1;
	}
	
	// Check that a valid value of valuetype was passed
	if (valuetype <= PARAM_VALUE_ERROR || valuetype >= PARAM_VALUE_TYPECOUNT) {
		return -1;
	}
	
	// If the new kvp is a list, check that childtype is not NULL
	if (valuetype == PARAM_VALUE_LIST && childtype == NULL) {
		return -1;
	}
	
	// Check the valuetype argument and create a new kvp object accordingly
	param_list_type_kvp *kvp;
	if (valuetype == PARAM_VALUE_LIST) {
		kvp = malloc(sizeof(struct param_list_type_kvp_parent));
	} else {
		kvp = malloc(sizeof(param_list_type_kvp));
	}
	if (kvp == NULL) {
		return -1;
	}
	
	// Set the key parameter of type
	if (asprintf(&kvp->key, "%s", key) == -1) {
		free(kvp);
		return -1;
	}
	
	// Set the type paramter of kvp
	kvp->type = valuetype;
	
	// If the new kvp is a list, set its child parameter
	if (valuetype == PARAM_VALUE_LIST) {
		((struct param_list_type_kvp_parent *) kvp)->child = param_list_type_incref(childtype);
	}
	
	// Add the kvp to the end of type
	if (param_list_type_ins_next(type, param_list_type_last(type), kvp) == -1) {
		param_list_type_kvp_dtor(kvp);
		return -1;
	}
	
	return 0;
}

int param_list_type_validate_param_list(const param_list_type_t *type, const param_list_t *list) {
	
	// Check that type & list are not NULL
	if (type == NULL || list == NULL) {
		return -1;
	}
	
	// Step through type and search list to see if an an entry exists for each key-value pair found in type
	param_list_type_p *position = param_list_type_first(type);
	int result = 0;
	do {
		param_list_type_kvp *kvp = param_list_type_get_kvp(position);
		param_t *param;
		if ((param = param_list_get_param_for_key(list, kvp->key)) == NULL || param->type != kvp->type) {
			result = -1;
			break;
		}
	
	} while ((position = param_list_type_next(position)));
	
	if (result == -1) {
		return -1;
	} else {
		return 0;
	}
}

static int param_list_type_print_kvps_recursive(const param_list_type_t *type, FILE *stream, char *padding) {
	
	// Step through type and print each kvp
	param_list_type_p *position = param_list_type_first(type);
	do {
		param_list_type_kvp *current = param_list_type_get_kvp(position);
		fprintf(stream, "%s%s: ", padding, current->key);
		
		// If current->type is PARAM_VALUE_LIST, print the valuetype before calling the recursive funtion for its child; otherwise, just print the valuetype
		if (current->type == PARAM_VALUE_LIST) {
			fprintf(stream, "PARAM_VALUE_LIST:\n");
			param_list_type_t *child = ((struct param_list_type_kvp_parent *) current)->child;
			char *newpadding;
			asprintf(&newpadding, "  %s", padding);
			param_list_type_print_kvps_recursive(child, stream, newpadding);
			free(newpadding);
		} else {
			fprintf(stream, "%s\n", param_string_for_valuetype(current->type));
		}
		
	} while ((position = param_list_type_next(position)));
	
	return 0;
}

int param_list_type_print_kvps(const param_list_type_t *type, FILE *stream) {
	
	// Check that type and stream are not NULL
	if (type == NULL || stream == NULL) {
		return -1;
	}
	
	return param_list_type_print_kvps_recursive(type, stream, "");
}


/***** Parameter List Type Manager Object Definitions *****/

struct param_list_tm_t {
	llist_t *types;
	size_t ref_count;
};

static void param_list_tm_type_dtor(void *self) {
	param_list_type_decref((param_list_type_t *) self);
}

param_list_tm_t *param_list_tm_create() {
	
	// Allocate storage for new type manager
	param_list_tm_t *tm = malloc(sizeof(param_list_tm_t));
	if (tm == NULL) {
		return NULL;
	}
	
	// Initialize default members
	tm->ref_count = 1;
	
	//  Create llist_t object to store types, if unsuccessfull free tm and return NULL
	if ((tm->types = llist_create(param_list_tm_type_dtor)) == NULL) {
		free(tm);
		return NULL;
	}
	
	return tm;
}

param_list_tm_t *param_list_tm_incref(param_list_tm_t *tm) {
	
	// Check that tm is not NULL
	if (tm == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return tm
	tm->ref_count++;
	return tm;
}

void param_list_tm_decref(param_list_tm_t *tm) {
	
	// Check that tm is not NULL
	if (tm == NULL) {
		return;
	}
	
	// Decrement the ref_count and free the type manager if ref_count == 0
	if (--tm->ref_count == 0) {
		llist_decref(tm->types);
		free(tm);
	}
}

size_t param_list_tm_size(const param_list_tm_t *tm) {
	return llist_size(tm->types);
}

param_list_tm_p *param_list_tm_first(const param_list_tm_t *tm) {
	return (param_list_tm_p *) llist_head(tm->types);
}

param_list_tm_p *param_list_tm_next(const param_list_tm_p *position) {
	return (param_list_tm_p *) llist_next( (llist_element_t *) position);
}

param_list_tm_p *param_list_tm_last(const param_list_tm_t *tm) {
	return (param_list_tm_p *) llist_tail(tm->types);
}

int param_list_tm_ins_next(param_list_tm_t *tm, param_list_tm_p *position, param_list_type_t *type) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_ins_next(tm->types, element, type);
}

int param_list_tm_rem_next(param_list_tm_t *tm, param_list_tm_p *position, param_list_type_t **type) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_rem_next(tm->types, element, (void **) type);
}

int param_list_tm_del_next(param_list_tm_t *tm, param_list_tm_p *position) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_del_next(tm->types, element);
}

param_list_type_t *param_list_tm_get_type(param_list_tm_p *position) {
	llist_element_t *element = (llist_element_t *) position;
	return (param_list_type_t *) llist_data(element);
}

int param_list_tm_define_type(param_list_tm_t *tm, const char *name, ... ) {
	
	// Check that NULL was not passed for tm or name
	if (tm == NULL || name == NULL) {
		return -1;
	}
	
	// Create new empty type object, if unsuccesfull return error
	param_list_type_t *type = param_list_type_create(name);
	if (type ==  NULL) {
		return -1;
	}
	
	// Step through & process the variable argument list
	const char *key;
	va_list ap;
	va_start(ap, name);
	
	int result = 0;
	
	while ((key = va_arg(ap, const char *))) {
		
		param_list_type_kvp *kvp;
		
		// Check the type of the key argument
		PARAM_VALUE_TYPE valuetype = va_arg(ap, PARAM_VALUE_TYPE);
		if (valuetype == PARAM_VALUE_ERROR || valuetype == PARAM_VALUE_TYPECOUNT) {
			result = -1;
			break;
		} else if (valuetype == PARAM_VALUE_LIST) {
			struct param_list_type_kvp_parent *kvp_p = malloc(sizeof(struct param_list_type_kvp_parent));
			if (kvp_p == NULL) {
				result = -1;
				break;
			}
			// Search the type manager using the key passed in the next argument
			param_list_type_t *childtype = param_list_tm_search(tm, va_arg(ap, char *));
			if (childtype == NULL) {
				result = -1;
				break;
			}
			
			kvp_p->child = param_list_type_incref(childtype);
			kvp = (param_list_type_kvp *) kvp_p;
		} else {
			if ((kvp = malloc(sizeof(param_list_type_kvp))) == NULL) {
				result = -1;
				break;
			}
		}
		
		// Set the type and key of kvp
		kvp->type = valuetype;
		if ((result = asprintf(&kvp->key, "%s", key)) == -1) {
			param_list_type_kvp_dtor(kvp);
			break;
		}
		
		// Add kvp to the end of type->kvpairs
		param_list_type_ins_next(type, param_list_type_last(type), kvp);
	}
	
	va_end(ap);
	
	if (result == -1) {
		param_list_type_dtor(type);
		return -1;
	}
	
	// Insert the new type object at the end of tm->types
	if (param_list_tm_ins_next(tm, param_list_tm_last(tm), type) == -1) {
		param_list_type_dtor(type);
		return -1;
	}
	
	return 0;
}

param_list_type_t *param_list_tm_search(param_list_tm_t *tm, const char *name) {
	
	// Check that NULL was not passed for tm or name
	if (tm == NULL || name == NULL) {
		return NULL;
	}
	
	// Check to see if the type manager is empty
	if (param_list_tm_size(tm) == 0) {
		return NULL;
	}
	
	// Step through tm->types and search for a type with the corresponding name
	param_list_type_t *search = NULL;
	param_list_tm_p *position = param_list_tm_first(tm);
	do {
		param_list_type_t *current = param_list_tm_get_type(position);
		
		if (strcmp(current->name, name) == 0) {
			search = current;
			break;
		}
		
	} while ((position = param_list_tm_next(position)));
	
	return search;
}


/***** Generic Parameter Data Object Type Definitions *****/

struct param_data_t {
	void (*dtor)(param_data_t *self);
	void *resource;
	param_list_t *(*build_list_for_type)(param_data_t *self, param_list_type_t *type);
	size_t ref_count;
};

param_data_t *param_data_incref(param_data_t *data) {
	
	// Check that data is not NULL
	if (data == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return data
	data->ref_count++;
	return data;
}

void param_data_decref(param_data_t *data) {
	
	// Check that data is not NULL
	if (data == NULL) {
		return;
	}
	
	// Decrement the ref_count and free data if ref_count == 0
	if (--data->ref_count == 0) {
		data->dtor(data);
		free(data);
	}
}

param_list_t *param_data_build_list_for_type(param_data_t *data, param_list_type_t *type) {
	
	// Check that data & type are not NULL
	if (data == NULL || type == NULL) {
		return NULL;
	}
	
	return data->build_list_for_type(data, type);
}


/***** Parameter JSON Data Object Definitions *****/

static void param_data_json_dtor(param_data_t *self) {
		json_decref((json_t *) self->resource);
}

static param_list_t *param_data_json_build_list_for_type_recursive(json_t *data, param_list_type_t *type) {
	
	// Create an empty parameter list object
	param_list_t *newlist = param_list_create(param_list_type_name(type));
	if (newlist == NULL) {
		return NULL;
	}
	
	// Step through the parameter list type definition and retrieve each entry from the json data
	int result = 0;
	param_list_type_p *position = param_list_type_first(type);
	do {
		
		// Get the lookup key & value type from the kvp definition of the current postion
		param_list_type_kvp *kvp = param_list_type_get_kvp(position);
		char *key = kvp->key;
		PARAM_VALUE_TYPE valuetype = kvp->type;
		
		// Search the json data with the lookup key
		json_t *search = json_object_get(data, key);
		if (search == NULL) {
			// The json data does not contain an entry for the lookup key
			result = -1;
			break;
		}
		
		// Match the type of the retrieved json data to the type expected for the key-value pair defined in the type entry
		param_t *parameter = NULL;
		int typematch = 0;
		json_type test_type;
		
		switch (test_type = json_typeof(search)) {

			case JSON_STRING: {
				
				if (valuetype != PARAM_VALUE_STRING) {
					typematch = -1;
					break;
				}
				const char *string = json_string_value(search);
				parameter = param_create(key, valuetype, (void *) string, strlen(string) + 1, free);
				break;
			}
			
			case JSON_INTEGER: {
				
				if (valuetype == PARAM_VALUE_INT) {
					json_int_t intval = json_integer_value(search);
					parameter = param_create(key, valuetype, (void *) &intval, sizeof(json_int_t), free);
					break;
				} else if (valuetype == PARAM_VALUE_REAL) {
					double real = json_number_value(search);
					parameter = param_create(key, valuetype, (void *) &real, sizeof(double), free);
				} else {
					typematch = -1;
					break;
				}
				break;
			}
			
			case JSON_REAL: {
				
				if (valuetype != PARAM_VALUE_REAL) {
					typematch = -1;
					break;
				}
				double real = json_real_value(search);
				parameter = param_create(key, valuetype, (void *) &real, sizeof(double), free);
				break;
			}
			
			case JSON_TRUE: case JSON_FALSE: {
				
				if (valuetype != PARAM_VALUE_BOOL) {
					typematch = -1;
					break;
				}
				bool boolval;
				test_type == JSON_TRUE ? (boolval = true) : (boolval = false);
				parameter = param_create(key, valuetype, (void *) &boolval, sizeof(bool), free);
				break;
			}
			
			case JSON_OBJECT: {
				
				if (valuetype != PARAM_VALUE_LIST) {
					typematch = -1;
					break;
				}
				param_list_type_t *childtype = ((struct param_list_type_kvp_parent *) kvp)->child;
				param_list_t *child;
				if ((child = param_data_json_build_list_for_type_recursive(search, childtype)) == NULL) {
					typematch = -1;
					break;
				}
				parameter = param_create(key, valuetype, (void *) child, sizeof(param_list_t *), param_list_child_list_dtor);
				break;
			}
			
			case JSON_NULL: {
				
				if (valuetype != PARAM_VALUE_POINTER) {
					typematch = -1;
					break;
				}
				void *null = NULL;
				parameter = param_create(key, valuetype, &null, sizeof(void *), free);
				break;
			}
			
			default: {
				typematch = -1;
			}
		}
		
		// Check if any error occured during the type matching
		if (typematch == -1) {
			result = -1;
			param_decref(parameter);
			break;
		}
		
		// Insert the parameter at the end of newlist
		if (param_list_ins_next(newlist, param_list_last(newlist), parameter) == -1) {
			result = -1;
			param_decref(parameter);
			break;
		}
		
	} while ((position = param_list_type_next(position)));
	
	// Check to see that no error occured before returning newlist
	if (result == -1) {
		param_list_decref(newlist);
		return NULL;
	} else {
		return newlist;
	}
}

static param_list_t *param_data_json_build_list_for_type(param_data_t *self, param_list_type_t *type) {
	
	json_t *json = (json_t *) self->resource;
	
	// Call the recursive function to build the parameter list
	return param_data_json_build_list_for_type_recursive(json, type);
}

param_data_t *param_data_json_create(FILE *stream) {
	
	// Check that NULL was not passed for stream
	if (stream == NULL) {
		return NULL;
	}
	
	// Allocate storage for the new JSON data object
	param_data_t *data = malloc(sizeof(param_data_t));
	if (data == NULL) {
		return NULL;
	}
	
	// Initialize default members
	data->dtor = param_data_json_dtor;
	data->build_list_for_type = param_data_json_build_list_for_type;
	data->ref_count = 1;
	
	// Decode the data from stream to create a new json_t object
	if ((data->resource = json_loadf(stream, 0, NULL)) == NULL) {
		free(data);
		return NULL;
	}
	
	return data;
}

param_list_t *param_json_build_list_for_type(param_list_tm_t *tm, const char *typename, FILE *stream) {
	
	// Check that tm, typename, and stream are not NULL
	if (tm == NULL || typename == NULL || stream == NULL) {
		return NULL;
	}
	
	// Retrieve the type definintion from the type manager
	param_list_type_t *type = param_list_tm_search(tm, typename);
	if (type == NULL) {
		return NULL;
	}
	
	// Load the json data
	param_data_t *data = param_data_json_create(stream);
	if (data == NULL) {
		return NULL;
	}
	
	// Build the parameter list
	param_list_t *list = param_data_build_list_for_type(data, type);
	
	// Cleanup the data resource
	param_data_decref(data);
	
	return list;
}

static param_list_t *param_json_build_list_no_type_recursive(json_t *data, const char *name) {
	
	// Create an empty parameter list object
	param_list_t *newlist = param_list_create(name);
	if (newlist == NULL) {
		return NULL;
	}
	
	// Process differently depending on whether data is a JSON object or a JSON array 
	json_type root_type = json_typeof(data);
	if (root_type == JSON_OBJECT) {
		
		const char *key;
		json_t *value;
		json_object_foreach(data, key, value) {
			
			// Get the type of value & create a new parameter
			json_type type;
			param_t *parameter = NULL;
			int result = 0;
			
			switch (type = json_typeof(value)) {
				
				case JSON_OBJECT: case JSON_ARRAY: {
					
					param_list_t *child;
					if ((child = param_json_build_list_no_type_recursive(value, key)) == NULL) {
						result = -1;
						break;
					}
					parameter = param_create(key, PARAM_VALUE_LIST, (void *) child, sizeof(param_list_t *), param_list_child_list_dtor);
					break;
				}
					
				case JSON_STRING: {
					
					const char *string = json_string_value(value);
					parameter = param_create(key, PARAM_VALUE_STRING, (void *) string, strlen(string) + 1, free);
					break;
				}
				
				case JSON_INTEGER: {
					
					json_int_t intval = json_integer_value(value);
					parameter = param_create(key, PARAM_VALUE_INT, (void *) &intval, sizeof(json_int_t), free);
					break;
				}
				
				case JSON_REAL: {
					
					double real = json_real_value(value);
					parameter = param_create(key, PARAM_VALUE_REAL, (void *) &real, sizeof(double), free);
					break;
				}
				
				case JSON_TRUE: case JSON_FALSE: {
					
					bool boolval;
					type == JSON_TRUE ? (boolval = true) : (boolval = false);
					parameter = param_create(key, PARAM_VALUE_BOOL, (void *) &boolval, sizeof(bool), free);
					break;
				}
				
				case JSON_NULL: {
					
					void *null = NULL;
					parameter = param_create(key, PARAM_VALUE_POINTER, &null, sizeof(void *), free);
					break;
				}
				
				default: {
					result = -1;
				}
			}
			
			// Check if any error occured
			if (result == -1) {
				param_decref(parameter);
				param_list_decref(newlist);
				return NULL;
			}
			
			// Insert the parameter at the end of newlist
			if (param_list_ins_next(newlist, param_list_last(newlist), parameter) == -1) {
				param_decref(parameter);
				param_list_decref(newlist);
				return NULL;
			}
		}
		
	} else if (root_type == JSON_ARRAY) {
		
		size_t index;
		json_t *value;
		
		json_array_foreach(data, index, value) {
			
			// Create a key for the current iteration
			char *key;
			if (asprintf(&key, "%zu", index) == -1) {
				param_list_decref(newlist);
				return NULL;
			}
			
			// Get the type of value & create a new parameter
			json_type type;
			param_t *parameter = NULL;
			int result = 0;
			
			switch (type = json_typeof(value)) {
				
				case JSON_OBJECT: case JSON_ARRAY: {
					
					param_list_t *child;
					if ((child = param_json_build_list_no_type_recursive(value, key)) == NULL) {
						result = -1;
						break;
					}
					parameter = param_create(key, PARAM_VALUE_LIST, (void *) child, sizeof(param_list_t *), param_list_child_list_dtor);
					break;
				}
					
				case JSON_STRING: {
					
					const char *string = json_string_value(value);
					parameter = param_create(key, PARAM_VALUE_STRING, (void *) string, strlen(string) + 1, free);
					break;
				}
				
				case JSON_INTEGER: {
					
					json_int_t intval = json_integer_value(value);
					parameter = param_create(key, PARAM_VALUE_INT, (void *) &intval, sizeof(json_int_t), free);
					break;
				}
				
				case JSON_REAL: {
					
					double real = json_real_value(value);
					parameter = param_create(key, PARAM_VALUE_REAL, (void *) &real, sizeof(double), free);
					break;
				}
				
				case JSON_TRUE: case JSON_FALSE: {
					
					bool boolval;
					type == JSON_TRUE ? (boolval = true) : (boolval = false);
					parameter = param_create(key, PARAM_VALUE_BOOL, (void *) &boolval, sizeof(bool), free);
					break;
				}
				
				case JSON_NULL: {
					
					void *null = NULL;
					parameter = param_create(key, PARAM_VALUE_POINTER, &null, sizeof(void *), free);
					break;
				}
				
				
				default: {
					result = -1;
				}
			}
			
			// Check if any error occured
			if (result == -1) {
				param_decref(parameter);
				param_list_decref(newlist);
				return NULL;
			}
			
			// Insert the parameter at the end of newlist
			if (param_list_ins_next(newlist, param_list_last(newlist), parameter) == -1) {
				param_decref(parameter);
				param_list_decref(newlist);
				return NULL;
			}
			
			// Cleanup
			free(key);
		}
		
	} else {
		return NULL;
	}
	
	return newlist;
}

param_list_t *param_json_build_list_no_type(const char *name, FILE *stream) {
	
	// Check that name and stream are not NULL
	if (name == NULL || stream == NULL) {
		return NULL;
	}
	
	// Load the json data
	param_data_t *data = param_data_json_create(stream);
	if (data == NULL) {
		return NULL;
	}
	
	// Call the recursive function to build the parameter list
	param_list_t *list = param_json_build_list_no_type_recursive((json_t *) data->resource, name);
	
	// CLeanup the data resource
	param_data_decref(data);
	
	return list;
}







