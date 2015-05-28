#define _GNU_SOURCE

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "PSD_Analysis.h"

#include "data_abstract.h"
#include "pulse.h"

point_t *csv_line_to_point(const csv_file_line_t *line) {
	
	// Check that line is not NULL
	if (line == NULL) {
		return NULL;
	}
	
	double x = atof(csv_file_entry(line, 0));
	double y = atof(csv_file_entry(line, 1));
	point_t *point = point_create(x,y);
	
	return point;
}

point_list_t *csv_file_to_point_list(const csv_file_t *csv_file) {
	
	// Check that csv_file is not NULL
	if (csv_file == NULL) {
		return NULL;
	}
	
	// Create new point list object
	point_list_t *list = point_list_create();
	if (list == NULL) {
		return NULL;
	}
	
	// Step through csv_file and convert each line to a point, then add to list
	csv_file_line_t *line = csv_file_first_line(csv_file);
	
	do {
		point_list_ins_next(list, point_list_last(list), csv_line_to_point(line));
	} while ((line = csv_file_next_line(csv_file, line)));
	
	return list;
}

csv_file_t *point_list_to_csv(const point_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return NULL;
	}
	
	csv_file_t *file = csv_file_create(",", 2);
	
	point_list_p *position = point_list_first(list);
	
	do {
		// Create newline at end of file->lists
		csv_file_line_t *file_end = csv_file_last_line(file);
		if (csv_file_add_line_next(file, file_end) == -1) {
			csv_file_decref(file);
			return NULL;
		}
		file_end = csv_file_last_line(file);	// DOES THIS NEED TO BE DONE AGAIN???????
		
		// Convert the x & y values of the point to string values
		char *x, *y;
		point_t *point = point_list_get_point(position);
		asprintf(&x, "%.10f", point_get_x(point));
		asprintf(&y, "%.10f", point_get_y(point));
		
		// Set the entries corresponding to x & y in the new line
		if (csv_file_set_entry(file_end, 0, x) == -1) {
			csv_file_decref(file);
			return NULL;
		}
		if (csv_file_set_entry(file_end, 1, y) == -1) {
			csv_file_decref(file);
			return NULL;
		}
		
		// Cleanup
		free(x);
		free(y);
		
	} while ((position = point_list_next(position)));
	
	return file;
}

point_list_t *load_csv_to_point_list(const char *path, const char *delimiter) {
	
	// Open csv file for file specified in path
	csv_file_t *csv_data = csv_file_create(delimiter, 2);
	if (csv_data == NULL) {
		return NULL;
	}
	
	// Open file specified for path
	FILE *csv_file = fopen(path, "r");
	if (csv_file == NULL) {
		csv_file_decref(csv_data);
		return NULL;
	}
	
	// Create csv file tye and load data from csv_file
	if (csv_file_loadf(csv_data, csv_file) == -1) {
		csv_file_decref(csv_data);
		fclose(csv_file);
		return NULL;
	}
	
	// Close csv_file
	fclose(csv_file);
	
	// Convert csv_data to point list
	point_list_t *data = csv_file_to_point_list(csv_data);
	if (data == NULL) {
		csv_file_decref(csv_data);
		return NULL;
	}
	
	// Free csv_data
	csv_file_decref(csv_data);
	
	// Verify ordering & uniqueness of the point list
	/*
	if (point_list_verify_x_ascending(data) != 1 || point_list_verify_x_unique(data) != 1) {
		point_list_decref(data);
		return NULL;
	} */
	
	return data;
}

point_list_t *load_badpulse_csv_to_point_list(const char *path, const char *delimiter) {
	
	// Open csv file for file specified in path
	csv_file_t *csv_data = csv_file_create(delimiter, 2);
	if (csv_data == NULL) {
		return NULL;
	}
	
	// Open file specified for path
	FILE *csv_file = fopen(path, "r");
	if (csv_file == NULL) {
		csv_file_decref(csv_data);
		return NULL;
	}
	
	// Create csv file tye and load data from csv_file
	if (csv_file_loadf(csv_data, csv_file) == -1) {
		csv_file_decref(csv_data);
		fclose(csv_file);
		return NULL;
	}
	
	// Close csv_file
	fclose(csv_file);
	
	// Convert csv_data to point list
	point_list_t *data = csv_file_to_point_list(csv_data);
	if (data == NULL) {
		csv_file_decref(csv_data);
		return NULL;
	}
	
	// Free csv_data
	csv_file_decref(csv_data);
	
	// Find the zero time-point index & position
	size_t t_zero;
	point_list_p *t_zero_p;
	if (pulse_find_time_zero(data, &t_zero_p, &t_zero) != 0) {
		point_list_decref(data);
		return NULL;
	}
	
	// Correct the x-values in the point list
	pulse_fix_bad_time_axis(data, pulse_find_time_stepsize(data, t_zero_p), t_zero);
	
	// Verify ordering & uniqueness of the point list
	if (point_list_verify_x_ascending(data) != 1 || point_list_verify_x_unique(data) != 1) {
		point_list_decref(data);
		return NULL;
	}
	
	return data;
}

point_list_t *read_hex_to_point_list(FILE* hexdata, struct psd_datarange_t range) {
	
	// Check that hexdata is not NULL
	if (hexdata == NULL) {
		return NULL;
	}
	
	// Set up buffer & call getline() to get the hex data in string form
	size_t buffersize = 0;
	char *buffer = NULL;
	if (getline(&buffer, &buffersize, hexdata) == -1) {
		return NULL;
	}
	
	// Create new point list object
	point_list_t *list = point_list_create();
	if (list == NULL) {
		return NULL;
	}
	
	// If the extended range flag is true, compute the starting value of xor
	if (range.ext_range == true) {
		range.xor -= (range.wpos - 1) * range.xinc;
	}
	
	// Parse the buffer string to convert hex values to doubles and calculate the corresponding point values
	char *token = strtok(buffer, " \n");
	double x_value = range.xor;
	do {
		// Calculate the y-value of from the hex data
		long int y_int = strtol(token, NULL, 0);
		double y_value = (125 - y_int) * range.yinc - range.yor;
		
		// Create a new point and insert it into list
		point_t *newpoint = point_create(x_value, y_value);
		point_list_ins_next(list, point_list_last(list), newpoint);
		
		// Calculate the next x-value
		x_value += range.xinc;
		
	} while ((token = strtok(NULL, " \n")) != NULL);
	
	// Cleanup
	free(buffer);
	
	return list;
}

struct psd_datarange_t psd_datarange_json_build_via_param_list(param_list_tm_t *tm, fm_manager_t *fm, const char *path, param_list_t **list) {
	
	// Check that tm, fm, & path are not NULL
	if (tm == NULL || fm == NULL || path == NULL) {
		return (struct psd_datarange_t) {NAN, NAN, NAN, NAN, -1, 0};
	}
	
	// Create the file reference
	fm_fileref_t *file = fm_manager_create_fileref_active(fm, path, FM_FILE_READ);
	
	// Define a parameter list type via the type manager
	param_list_tm_define_type(tm, "DataRange", "Extended Range?", PARAM_VALUE_BOOL, "WPOS", PARAM_VALUE_INT, "XOR", PARAM_VALUE_REAL, "XINC", PARAM_VALUE_REAL, "YOR", PARAM_VALUE_REAL, "YINC", PARAM_VALUE_REAL, NULL);
	
	// Build a parameter list from the data range file using the defined parameter type
	param_list_t *newlist = param_json_build_list_for_type(tm, "DataRange", fm_fileref_stream(file));
	
	// Build a psd_datarange_t struct from the parameter list
	struct psd_datarange_t range;
	range.xor = param_list_get_real(newlist, "XOR");
	range.xinc = param_list_get_real(newlist, "XINC");
	range.yor = param_list_get_real(newlist, "YOR");
	range.yinc = param_list_get_real(newlist, "YINC");
	range.ext_range = param_list_get_bool(newlist, "Extended Range?");
	range.wpos = param_list_get_int(newlist, "WPOS", NULL);
	
	// If list is not NULL, update it to point to newlist, otherwise destroy newlist
	if (list) {
		*list = newlist;
	} else {
		param_list_decref(newlist);
	}
	
	return range;
}


/***** Pulse Filter Type Object Definitions *****/

struct psd_filter_type_t {
	char *name;
	psd_filter_method_f method;
	//psd_filter_validate_f validate;
	param_list_type_t *param_type;
	size_t input_num;
	size_t ref_count;
};

psd_filter_type_t *psd_filter_type_create(const char *name, psd_filter_method_f method, param_list_type_t *param_type, size_t input_num) {
	
	// Check that name & method are not NULL
	if (name == NULL || method == NULL) {
		return NULL;
	}
	
	// Allocate storage for the new type object
	psd_filter_type_t *type = malloc(sizeof(psd_filter_type_t));
	
	// Initialize default members
	type->method = method;
	type->param_type = param_list_type_incref(param_type);
	type->ref_count = 1;
	type->input_num = input_num;
	
	// Allocate storage for name & copy the string
	if (asprintf(&type->name, "%s", name) == -1) {
		free(type);
		return NULL;
	}
	
	return type;
}

static void psd_filter_type_dtor(void *self_) {
	
	psd_filter_type_t *self = (psd_filter_type_t *) self_;
	if (self != NULL) {
		free(self->name);
		param_list_type_decref(self->param_type);
		free(self);
	}
}

psd_filter_type_t *psd_filter_type_incref(psd_filter_type_t *type) {
	
	// Check that type is not NULL
	if (type == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return type
	type->ref_count++;
	return type;
}

void psd_filter_type_decref(psd_filter_type_t *type) {
	
	// Check that type is not NULL
	if (type == NULL) {
		return;
	}
	
	// Decrement the ref_count and call the destructor if ref_count == 0
	if (--type->ref_count == 0) {
		psd_filter_type_dtor(type);
	}
}


/***** Pulse Filter Method, Validate, & Constructor Definintions *****/

static int psd_filter_method_datainput(param_list_t *params, point_list_t ***inputs, point_list_t **output, bool new) {
	
	// This method does nothing
	
	return 0;
}

static int psd_filter_method_moving_window_average(param_list_t *params, point_list_t ***inputs, point_list_t **output, bool new) {
	
	// Get the wsize parameter from the parameter list
	int err;
	size_t wsize = param_list_get_int(params, "wsize", &err);
	if (err == -1) {
		return -1;
	}
	
	// Get the single input
	point_list_t *pulse = **inputs;
	
	if (new == true) {
		*output = pulse_moving_window_average_new(pulse, wsize);
	} else {
		*output = pulse_moving_window_average(pulse, wsize);
	}
	
	if (*output == NULL) {
		return -1;
	} else {
		return 0;
	}
}

static int psd_filter_method_add(param_list_t *params, point_list_t ***inputs, point_list_t **output, bool new) {
	
	// Get the two inputs
	point_list_t *data1 = **inputs;
	point_list_t *data2 = *(*inputs + 1);
	
	if (new == true) {
		*output = pulse_add(data1, data2);
	} else {
		*output = pulse_add_new(data1, data2);
	}
	
	return 0;
}

/*

static psd_filter_type_t *psd_filter_ctor_moving_window_average() {
	
	return psd_filter_type_create("psd_filter_moving_window_average", psd_filter_method_moving_window_average, NULL, 1);
}

*/


/***** Pulse Filter Type List Object Definitions *****/

struct psd_filter_type_list_t {
	llist_t *types;
	size_t ref_count;
};

static void psd_filter_type_list_dtor(void *self) {
	
	psd_filter_type_decref((psd_filter_type_t *) self);
}

psd_filter_type_list_t *psd_filter_type_list_create() {
	
	// Allocate storage for the new type list object
	psd_filter_type_list_t *list = malloc(sizeof(psd_filter_type_list_t));
	if (list == NULL) {
		return NULL;
	}
	
	// Initialize default members
	list->ref_count = 1;
	
	// Create an llist_t object for types, if unsuccesful destroy list and return NULL
	if ((list->types = llist_create(psd_filter_type_list_dtor)) == NULL) {
		free(list);
		return NULL;
	}
	
	return list;
}

psd_filter_type_list_t *psd_filter_type_list_incref(psd_filter_type_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return list
	list->ref_count++;
	return list;
}

void psd_filter_type_list_decref(psd_filter_type_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return;
	}
	
	// Decrement the ref_count and free the list if ref_count == 0
	if (--list->ref_count == 0) {
		llist_decref(list->types);
		free(list);
	}
}

size_t psd_filter_type_list_size(psd_filter_type_list_t *list) {
	return llist_size(list->types);
}

psd_filter_type_list_p *psd_filter_type_list_first(psd_filter_type_list_t *list) {
	return (psd_filter_type_list_p *) llist_head(list->types);
}

psd_filter_type_list_p *psd_filter_type_list_next(psd_filter_type_list_p *position) {
	return (psd_filter_type_list_p *) llist_next((llist_element_t *) position);
}

psd_filter_type_list_p *psd_filter_type_list_last(psd_filter_type_list_t *list) {
	return (psd_filter_type_list_p *) llist_tail(list->types);
}

int psd_filter_type_list_ins_next(psd_filter_type_list_t *list, psd_filter_type_list_p *position, psd_filter_type_t *type) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_ins_next(list->types, element, type);
}

int psd_filter_type_list_rem_next(psd_filter_type_list_t *list, psd_filter_type_list_p *position, psd_filter_type_t **type) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_rem_next(list->types, element, (void **) type);
}

int psd_filter_type_list_del_next(psd_filter_type_list_t *list, psd_filter_type_list_p *position) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_del_next(list->types, element);
}

psd_filter_type_t *psd_filter_type_list_get_type(psd_filter_type_list_p *position) {
	llist_element_t *element = (llist_element_t *) position;
	return (psd_filter_type_t *) llist_data(element);
}


/***** Pulse Filter Call Handler Definitions *****/

struct psd_filter_call_t {
	char *name;
	psd_filter_type_t *type;
	param_list_t *params;
	point_list_t ***inputs;
	point_list_t *output;
	char *output_refname;
	bool new;
	size_t link_count;
	psd_filter_call_t *firstlink;
	size_t ref_count;
};

static void psd_filter_call_dtor(void *self_) {
	
	psd_filter_call_t *self = (psd_filter_call_t *) self_;
	if (self != NULL) {
		free(self->name);
		psd_filter_type_decref(self->type);
		param_list_decref(self->params);
		free(self->inputs);
		if (self->new == true && self->output != NULL) {
			point_list_decref(self->output);
		}
		free(self->output_refname);
		free(self);
	}
}

psd_filter_call_t *psd_filter_call_create(psd_filter_type_t *type, param_list_t *params) {
	
	// Check that type is not NULL
	if (type == NULL) {
		return NULL;
	}
	
	// Allocate storage for the new call object
	psd_filter_call_t *call = malloc(sizeof(psd_filter_call_t));
	
	// Initialize default members
	call->type = psd_filter_type_incref(type);
	call->params = param_list_incref(params);
	call->output = NULL;
	call->output_refname = NULL;
	call->new = false;
	call->link_count = 0;
	call->firstlink = NULL;
	call->ref_count = 1;
	
	// Allocate storage for name & copy the string
	if (asprintf(&call->name, "%s", type->name) == -1) {
		psd_filter_call_dtor(call);
		return NULL;
	}
	
	// Allocate storage for & initialize the inputs list
	call->inputs = malloc(type->input_num * sizeof(point_list_t *));
	for (size_t i = 0; i < type->input_num; i++) {
		*(call->inputs + i) = NULL;
	}
	
	return call;
}

psd_filter_call_t *psd_filter_call_incref(psd_filter_call_t *call) {
	
	// Check that call is not NULL
	if (call == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return call
	call->ref_count++;
	return call;
}

void psd_filter_call_decref(psd_filter_call_t *call) {
	
	// Check that call is not NULL
	if (call == NULL) {
		return;
	}
	
	// Decrement the ref_count and call the destructor if ref_count == 0
	if (--call->ref_count == 0) {
		psd_filter_call_dtor(call);
	}	
}

const char *psd_filter_call_name(const psd_filter_call_t *call) {
	return call->name;
}

psd_filter_call_t *psd_filter_call_copy(const psd_filter_call_t *call) {
	
	// Check that call is not NULL
	if (call == NULL) {
		return NULL;
	}
	
	// Create a copy of the parameter list inside call
	param_list_t *params = param_list_copy(call->params);
	if (params == NULL) {
		return NULL;
	}
	
	// Create the new call object
	psd_filter_call_t *copy = psd_filter_call_create(call->type, params);
	if (copy == NULL) {
		param_list_decref(params);
		return NULL;
	}
	
	return copy;
}

int psd_filter_call_print_with_padding(const psd_filter_call_t *call, FILE *stream, const char *pad) {
	
	// Check that call and stream are not NULL
	if (call == NULL || stream == NULL) {
		return -1;
	}
	
	fprintf(stream, "%sTypename: %s\n", pad, call->type->name);
	fprintf(stream, "%sValue of params pointer: %p\n", pad, call->params);
	fprintf(stream, "%sValue(s) of input pointer(s):\n", pad);
	
	for (size_t i = 0; i < call->type->input_num; i++) {
		point_list_t **input_p = *(call->inputs + i);
		fprintf(stream, "%s  Input %zu: %p\t(which points to: %p)\n", pad, i + 1, input_p, input_p ? *input_p : NULL );
	}
	
	fprintf(stream, "%sValue of output pointer: %p\n", pad, call->output);
	fprintf(stream, "%sValue of new: %s\n", pad, call->new ? "true" : "false");
	fprintf(stream, "%sValue of link_count: %zu\n", pad, call->link_count);
	fprintf(stream, "%sValue of firstlink pointer: %p\n", pad, call->firstlink);
	fprintf(stream, "%sValue of ref_count: %zu\n", pad, call->ref_count);
	
	return 0;
}


/***** Pulse Filter Call List Object Definitions *****/

struct psd_filter_call_list_t {
	llist_t *calls;
	size_t ref_count;
};

static void psd_filter_call_list_dtor(void *self) {
	
	psd_filter_call_decref((psd_filter_call_t *) self);
}

psd_filter_call_list_t *psd_filter_call_list_create() {
	
	// Allocate storage for the new call list object
	psd_filter_call_list_t *list = malloc(sizeof(psd_filter_call_list_t));
	if (list == NULL) {
		return NULL;
	}
	
	// Initialize default members
	list->ref_count = 1;
	
	// Create an llist_t object for calls, if unsuccessful destroy list and return NULL
	if ((list->calls = llist_create(psd_filter_call_list_dtor)) == NULL) {
		free(list);
		return NULL;
	}
	
	return list;
}

psd_filter_call_list_t *psd_filter_call_list_incref(psd_filter_call_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return list
	list->ref_count++;
	return list;
}

void psd_filter_call_list_decref(psd_filter_call_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return;
	}
	
	// Decrement the ref_count and free the list if ref_count == 0
	if (--list->ref_count == 0) {
		llist_decref(list->calls);
		free(list);
	}
}

size_t psd_filter_call_list_size(const psd_filter_call_list_t *list) {
	return llist_size(list->calls);
}

psd_filter_call_list_p *psd_filter_call_list_first(const psd_filter_call_list_t *list) {
	return (psd_filter_call_list_p *) llist_head(list->calls);
}

psd_filter_call_list_p *psd_filter_call_list_next(const psd_filter_call_list_p *position) {
	return (psd_filter_call_list_p *) llist_next((llist_element_t *) position);
}

psd_filter_call_list_p *psd_filter_call_list_last(const psd_filter_call_list_t *list) {
	return (psd_filter_call_list_p *) llist_tail(list->calls);
}

int psd_filter_call_list_ins_next(psd_filter_call_list_t *list, psd_filter_call_list_p *position, psd_filter_call_t *call) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_ins_next(list->calls, element, call);
}

int psd_filter_call_list_rem_next(psd_filter_call_list_t *list, psd_filter_call_list_p *position, psd_filter_call_t **call) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_rem_next(list->calls, element, (void **) call);
}

int psd_filter_call_list_del_next(psd_filter_call_list_t *list, psd_filter_call_list_p *position) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_del_next(list->calls, element);
}

psd_filter_call_t *psd_filter_call_list_get_call(const psd_filter_call_list_p *position) {
	llist_element_t *element = (llist_element_t *) position;
	return (psd_filter_call_t *) llist_data(element);
}

psd_filter_call_t *psd_filter_call_list_get_call_for_index(const psd_filter_call_list_t *list, size_t index) {
	
	psd_filter_call_list_p *position = psd_filter_call_list_first(list);
	
	while (index-- > 0) {
		
		if (position == NULL) {
			return NULL;
		}
		position = psd_filter_call_list_next(position);
	}
	
	// Check that position is not no before returning
	if (position == NULL) {
		return NULL;
	} else {
		return psd_filter_call_list_get_call(position);
	}
}

psd_filter_call_list_t *psd_filter_call_list_copy(const psd_filter_call_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return NULL;
	}
	
	// Allocate the new call list object
	psd_filter_call_list_t *newlist = psd_filter_call_list_create();
	if (newlist == NULL) {
		return NULL;
	}
	
	// Steo through list and copy each call to newlist
	psd_filter_call_list_p *position = psd_filter_call_list_first(list);
	do {
		psd_filter_call_t *copy = psd_filter_call_copy(psd_filter_call_list_get_call(position));
		psd_filter_call_list_ins_next(newlist, psd_filter_call_list_last(newlist), copy);
		
	} while ((position = psd_filter_call_list_next(position)));
	
	return newlist;
}

point_list_t *psd_filter_call_list_exec(psd_filter_call_list_t *list, param_list_t **outputs) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return NULL;
	}
	
	// Check that list is not zero in size
	if (psd_filter_call_list_size(list) == 0) {
		return NULL;
	}
	
	// If outputs is not NULL, create a new parameter list object to hold the output reference from calls that will create one
	param_list_t *output_params = NULL;
	if (outputs != NULL) {
		output_params = param_list_create("psd_filter_call_list_outputs");
		if (output_params == NULL) {
			return NULL;
		}
	}
	
	// Step through the list and execute each call object
	psd_filter_call_list_p *position = psd_filter_call_list_first(list);
	int result = 0;
	point_list_t *output_list = NULL;
	do {
		// Get the call object
		psd_filter_call_t *call = psd_filter_call_list_get_call(position);
		
		// Call the method found for the objects type
		if (call->type->method(call->params, call->inputs, &call->output, call->new) == -1) {
			result = -1;
			break;
		}
		
		// Update the value of output_list
		output_list = call->output;
		
		// If an output_refname string is found in the call object, add the output of the call to the output_params list (if it exists!)
		if (output_params != NULL) {
			if (call->output_refname != NULL) {
				if (param_list_set_value(output_params, call->output_refname, PARAM_VALUE_POINTER, &call->output, sizeof(point_list_t *), free) == -1) {
					result = -1;
					break;
				}
			}
		}
		
	} while ((position = psd_filter_call_list_next(position)));
	
	// Check if any error occured
	if (result == -1) {
		param_list_decref(output_params);
		return NULL;
	}
	
	// If outputs is not NULL, dereference & set it to output_params
	if (outputs != NULL) {
		*outputs = output_params;
	}
	
	return output_list;
}


int psd_filter_call_list_print_calls(const psd_filter_call_list_t *list, FILE *stream) {
	
	// Check that list sand stream are not NULL
	if (list == NULL || stream == NULL) {
		return -1;
	}
	
	// Check to see if list is empty
	if (psd_filter_call_list_size(list) == 0) {
		fprintf(stream, "Error: There are no calls stored in list!\n");
		return -1;
	}
	
	// Step through list and print each call
	psd_filter_call_list_p *position = psd_filter_call_list_first(list);
	int result = 0;
	size_t index = 0;
	do {
		
		psd_filter_call_t *call = psd_filter_call_list_get_call(position);
		
		fprintf(stream, "Entry %zu:\t\t(at address: %p)\n", index, call);
		
		if (psd_filter_call_print_with_padding(call, stream, "  ") == -1) {
			result = -1;
			break;
		}
		
		index++;
		
	} while ((position = psd_filter_call_list_next(position)));
	
	return result;
}


/***** Pulse Filter Type Manager Object Definitions *****/

struct psd_filter_tm_t {
	psd_filter_type_list_t *types;
	param_list_tm_t *param_tm;
	size_t ref_count;
};

static void psd_filter_tm_dtor(psd_filter_tm_t *self) {
	
	if (self != NULL) {
		psd_filter_type_list_decref(self->types);
		param_list_tm_decref(self->param_tm);
		free(self);
	}
}

static int psd_filter_tm_init_filter_types(psd_filter_tm_t *self) {
	
	
	// Initialize the special data input filter
	if (psd_filter_tm_define_type(self, "datainput", psd_filter_method_datainput, NULL, 1) == -1) {
		return -1;
	}
	
	// Initialize the moving window average filter
	if (param_list_tm_define_type(self->param_tm, "psd_filter_moving_window_average_params", "wsize", PARAM_VALUE_INT, NULL) == -1) {
		return -1;
	}
	if (psd_filter_tm_define_type(self, "psd_filter_moving_window_average", psd_filter_method_moving_window_average, "psd_filter_moving_window_average_params", 1) == -1) {
		return -1;
	}
	
	// Initialize the addition filter
	if (psd_filter_tm_define_type(self, "psd_filter_add", psd_filter_method_add, NULL, 2) == -1) {
		return -1;
	}
	
	return 0;
}

psd_filter_tm_t *psd_filter_tm_create() {
	
	// Allocate storage for the new manager object
	psd_filter_tm_t *tm = malloc(sizeof(psd_filter_tm_t));
	if (tm == NULL) {
		return NULL;
	}
	
	// Initialize default members
	tm->ref_count = 1;
	
	// Create a psd_filter_type_list_t object for types, if unsuccessful destroy list and return NULL
	if ((tm->types = psd_filter_type_list_create()) == NULL) {
		free(tm);
		return NULL;
	}
	
	// Create a param_list_tm_t object for param_tm, if unsuccesful destroy list and return NULL
	if ((tm->param_tm = param_list_tm_create()) == NULL) {
		psd_filter_tm_dtor(tm);
		return NULL;
	}
	
	// Initialize the filter type definitions
	if (psd_filter_tm_init_filter_types(tm) == -1) {
		psd_filter_tm_dtor(tm);
		return NULL;
	}
	
	return tm;
}

psd_filter_tm_t *psd_filter_tm_incref(psd_filter_tm_t *tm) {
	
	// Check that tm is not NULL
	if (tm == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return tm
	tm->ref_count++;
	return tm;
}

void psd_filter_tm_decref(psd_filter_tm_t *tm) {
	
	// Check that tm is not NULL
	if (tm == NULL) {
		return;
	}
	
	// Decrement the ref_count and free tm if ref_count == 0
	if (--tm->ref_count == 0) {
		psd_filter_tm_dtor(tm);
	}
}

param_list_tm_t *psd_filter_tm_get_param_tm(const psd_filter_tm_t *tm) {
	return tm->param_tm;
}

int psd_filter_tm_define_type(psd_filter_tm_t *tm, const char *name, psd_filter_method_f method, const char *param_typename, size_t input_num) {
	
	// Check that tm, name, & method are not NULL
	if (tm == NULL || name == NULL || method == NULL) {
		return -1;
	}
	
	// If param_typename is specified, find the corresponding parameter list type object in tm->param_tm; otherwise, append "params" to the typename and create a new empty parameter list
	param_list_type_t *param_type;
	if (param_typename != NULL) {
		param_type = param_list_tm_search(tm->param_tm, param_typename);
		if (param_type == NULL) {
			return -1;
		}
	} else {
		char *new_param_typename;
		if(asprintf(&new_param_typename, "%s%s", name, "_params") == -1) {
			return -1;
		}
		param_list_type_t *new_param_type = param_list_type_create(new_param_typename);
		free(new_param_typename);
		if (new_param_type == NULL) {
			return -1;
		}
		if (param_list_tm_ins_next(tm->param_tm, param_list_tm_last(tm->param_tm), new_param_type) == -1) {
			param_list_type_decref(new_param_type);
			return -1;
		}
		param_type = new_param_type;
	}
	
	// Create the new type object
	psd_filter_type_t *newtype = psd_filter_type_create(name, method, param_type, input_num);
	if (newtype == NULL) {
		return -1;
	}
	
	// Generate & add the default filter parameter to the parameter list type object
	if (param_list_type_add_kvp(param_type, "Filter", PARAM_VALUE_STRING, NULL) == -1) {
		psd_filter_type_decref(newtype);
		return -1;
	}
	
	// Generate & add the default input parameters to the parameter list type object
	int result = 0;
	for (size_t i = 0; i < input_num; i++) {
		
		// Create a key string for the name of the corresponding input
		char *input_key;
		if (asprintf(&input_key, "%s%zu", "Input", i + 1) == -1) {
			result = -1;
			break;
		}
		
		// Add a new entry to the parameter type definition
		if (param_list_type_add_kvp(param_type, input_key, PARAM_VALUE_INT, NULL) == -1) {
			free(input_key);
			result = -1;
			break;
		} else {
			free(input_key);
		}
	}
	// Check if any errors occured
	if (result == -1) {
		psd_filter_type_decref(newtype);
		return -1;
	}
	
	// Add the new type to tm
	if (psd_filter_type_list_ins_next(tm->types, psd_filter_type_list_last(tm->types), newtype) == -1) {
		psd_filter_type_decref(newtype);
		return -1;
	}
	
	return 0;
}

psd_filter_type_t *psd_filter_tm_search(psd_filter_tm_t *tm, const char *name) {
	
	// Check that tm & name are not NULL
	if (tm == NULL || name == NULL) {
		return NULL;
	}
	
	// Check to see if the type manager is empty
	if (psd_filter_type_list_size(tm->types) == 0) {
		return NULL;
	}
	
	// Step through tm->types and search for a type with the corresponding name
	psd_filter_type_t *search = NULL;
	psd_filter_type_list_p *position = psd_filter_type_list_first(tm->types);
	do {
		psd_filter_type_t *current = psd_filter_type_list_get_type(position);
		
		if (strcmp(current->name, name) == 0) {
			search = current;
			break;
		}
		
	} while ((position = psd_filter_type_list_next(position)));
	
	return search;
}

psd_filter_call_list_t *psd_filter_tm_build_call_list(psd_filter_tm_t *tm, param_list_t *procedure, param_list_t *data_inputs) {
	
	// Check that fm, procedure, & data_inputs are not NULL
	if (tm == NULL || procedure == NULL) {
		return NULL;
	}
	
	// Check that procedure & data_inputs are not zero in size
	if (param_list_size(procedure) == 0 || param_list_size(data_inputs) == 0) {
		return NULL;
	}
	
	// Allocate storage for the new call list
	psd_filter_call_list_t *filterlist = psd_filter_call_list_create();
	if (filterlist == NULL) {
		return NULL;
	}
	
	// Step through the procedure list and build the new call list
	param_list_p *position = param_list_first(procedure);
	int result = 0;
	size_t index = 0;
	
	do {	
		// Get the sublist stored at the current position
		char *subkey;
		if(asprintf(&subkey, "%zu", index) == -1) {
			result = -1;
			break;
		}
		param_list_t *sublist = param_list_get_list(procedure, subkey);
		if (sublist == NULL) {
			result = -1;
			break;
		}
		free(subkey);
		
		// Get the name of the filter
		char *name = param_list_get_string(sublist, "Filter");
		if (name == NULL) {
			result = -1;
			break;
		}
		
		// Retrieve the filter type definition from the type manager
		psd_filter_type_t *type = psd_filter_tm_search(tm, name);
		if (type == NULL) {
			result = -1;
			break;
		}
		
		// If the filter type has a param_type member defined for it, validate the sublist using the param_type information
		if (type->param_type != NULL) {
			if (param_list_type_validate_param_list(type->param_type, sublist)) {
				result = -1;
				break;
			}
		}
		
		// Create a new filter call object
		psd_filter_call_t *call = psd_filter_call_create(type, sublist);
		if (call == NULL) {
			result = -1;
			break;
		}
		
		// If the sublist contains an output reference name, increment call->link_count and add the string to the call object
		char *output_refname;
		if ((output_refname = param_list_get_string(sublist, "Output")) != NULL) {
			call->link_count++;
			if(asprintf(&call->output_refname, "%s", output_refname) == -1) {
				result = -1;
				break;
			}
		}
		
		// Connect the filter call input pointers
		if (strcmp(name, "datainput") == 0) {
			// Handle the special case when the filter is datainput
			
			// Retrieve the lookup string from the value stored in the sublist
			char *lookup = param_list_get_string(sublist, "Input1");
			if (lookup == NULL) {
				psd_filter_call_decref(call);
				result = -1;
				break;
			}
			
			// Retrieve the pointer value stored in data_inputs under the key contained in lookup and set it to the call output
			point_list_t *data_input = (point_list_t *) param_list_get_pointer(data_inputs, lookup);
			if (data_input == NULL) {
				psd_filter_call_decref(call);
				result = -1;
				break;
			}
			call->output = data_input;
			
		} else {
			// Handle the normal case for all other filters
			
			int input_result = 0;
			
			for (size_t i = 0; i < type->input_num; i++) {
				
				// Get the index for the previous call that needs to be linked to the current input
				char *lookup_string;
				if (asprintf(&lookup_string, "Input%zu", i + 1) == -1) {
					input_result = -1;
					break;
				}
				int err;
				size_t prev_call_index = param_list_get_int(sublist, lookup_string, &err);
				if (err == -1) {
					input_result = -1;
					break;
				}
				free(lookup_string);
				
				// Retrieve the output pointer from the previous call & link it to the current input
				psd_filter_call_t *prev_call = psd_filter_call_list_get_call_for_index(filterlist, prev_call_index);
				if (prev_call == NULL) {
					input_result = -1;
					break;
				}
				*(call->inputs + i) = &prev_call->output;
				
				// Increment the link count of the previous call and handle setting the new flag in the calls linked to prev_call
				if (++prev_call->link_count == 1) {
					prev_call->firstlink = call;
					
				} else if (prev_call->link_count == 2) {
					if (prev_call->firstlink) {
						prev_call->firstlink->new = true;
					}
					call->new = true;
					
				} else if (prev_call->link_count > 2) {
					call->new = true;
					
				} else {
					input_result = -1;
					break;
				}
				
			}
			
			// Check if any errors occured within the for loop
			if (input_result == -1) {
				psd_filter_call_decref(call);
				result = -1;
				break;
			}
			
		}
		
		// Add the call to the call list
		if (psd_filter_call_list_ins_next(filterlist, psd_filter_call_list_last(filterlist), call) == -1) {
			psd_filter_call_decref(call);
			result = -1;
			break;
		}

		// Increment the index
		index++;
		
	} while ((position = param_list_next(position)));
	
	// Check to see if any error occured
	if (result == -1) {
		psd_filter_call_list_decref(filterlist);
		return NULL;
	}
	
	return filterlist;
}



