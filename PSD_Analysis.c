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
	psd_filter_validate_f validate;
	size_t input_num;
	size_t ref_count;
};

psd_filter_type_t *psd_filter_type_create(const char *name, psd_filter_method_f method, psd_filter_validate_f validate, size_t input_num) {
	
	// Allocate storage for the new type object
	psd_filter_type_t *type = malloc(sizeof(psd_filter_type_t));
	
	// Initialize default members
	type->method = method;
	type->validate = validate;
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

static int psd_filter_method_datainput(param_list_t *params, point_list_t **inputs, point_list_t **output, bool new) {
	
	// This method does not do anything other than make the input available at the call's ouput
	*output = *inputs;
	
	return 0;
}

static int psd_filter_validate_datainput(param_list_t *params) {
	
	// There are no parameters to validate
	
	return 0;
}

static psd_filter_type_t *psd_filter_ctor_datainput() {
	
	return psd_filter_type_create("datainput", psd_filter_method_datainput, psd_filter_validate_datainput, 1);
}

static int psd_filter_method_moving_window_average(param_list_t *params, point_list_t **inputs, point_list_t **output, bool new) {
	
	// Get the wsize parameter from the parameter list
	int err;
	size_t wsize = param_list_get_int(params, "wsize", &err);
	if (err == -1) {
		return -1;
	}
	
	point_list_t *pulse = *inputs;
	
	if (new == true) {
		*output = pulse_moving_window_average_new(pulse, wsize);
	} else {
		*output = pulse_moving_window_average(pulse, wsize);
	}
	
	return 0;
}

static int psd_filter_validate_moving_window_average(param_list_t *params) {
	
	
	
	return 0;
}

static psd_filter_type_t *psd_filter_ctor_moving_window_average() {
	
	return psd_filter_type_create("psd_filter_moving_window_average", psd_filter_method_moving_window_average, psd_filter_validate_moving_window_average, 1);
}


/***** Pulse Filter Type List Object Definitions *****/

struct psd_filter_type_list_t {
	llist_t *types;
	size_t ref_count;
};

psd_filter_type_list_t *psd_filter_type_list_create() {
	
	// Allocate storage for the new type list object
	psd_filter_type_list_t *list = malloc(sizeof(psd_filter_type_list_t));
	if (list == NULL) {
		return NULL;
	}
	
	// Initialize default members
	list->ref_count = 1;
	
	// Create an llist_t object for calls, if unsuccesful destroy list and return NULL
	if ((list->types = llist_create(psd_filter_type_dtor)) == NULL) {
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
	point_list_t **inputs;
	point_list_t *output;
	bool new;
	size_t ref_count;
};

static void psd_filter_call_dtor(void *self_) {
	
	psd_filter_call_t *self = (psd_filter_call_t *) self_;
	if (self != NULL) {
		free(self->name);
		psd_filter_type_decref(self->type);
		param_list_decref(self->params);
		free(self->inputs);
		if (self->new == true) {
			point_list_decref(self->output);
		}
		free(self);
	}
}

psd_filter_call_t *psd_filter_call_create(psd_filter_type_t *type, param_list_t *params) {
	
	// Check that type is not NULL
	if (type == NULL) {
		return NULL;
	}
	
	// Validate the parameter list
	if (type->validate(params) == -1) {
		return NULL;
	}
	
	// Allocate storage for the new call object
	psd_filter_call_t *call = malloc(sizeof(psd_filter_call_t));
	
	// Initialize default members
	call->type = psd_filter_type_incref(type);
	call->params = params;
	call->ref_count = 1;
	call->new = true;
	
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


/***** Pulse Filter Call List Object Definitions *****/

struct psd_filter_call_list_t {
	llist_t *calls;
	size_t ref_count;
};

psd_filter_call_list_t *psd_filter_call_list_create() {
	
	// Allocate storage for the new call list object
	psd_filter_call_list_t *list = malloc(sizeof(psd_filter_call_list_t));
	if (list == NULL) {
		return NULL;
	}
	
	// Initialize default members
	list->ref_count = 1;
	
	// Create an llist_t object for calls, if unsuccessful destroy list and return NULL
	if ((list->calls = llist_create(psd_filter_call_dtor)) == NULL) {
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
	}
}

static int psd_filter_tm_init_filter_types(psd_filter_tm_t *self) {
	
	psd_filter_type_t *type;
	
	if((type = psd_filter_ctor_datainput()) != NULL) {
		psd_filter_type_list_ins_next(self->types, psd_filter_type_list_last(self->types), type);
	} else {
		return -1;
	}
	
	if((type = psd_filter_ctor_moving_window_average()) != NULL) {
		psd_filter_type_list_ins_next(self->types, psd_filter_type_list_last(self->types), type);
	} else {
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


psd_filter_call_list_t *psd_filter_tm_build_call_list(psd_filter_tm_t *tm, param_list_t *procedure, ...) {
	
	// Check that fm & procedure are not NULL
	if (tm == NULL || procedure == NULL) {
		return NULL;
	}
	
	// Allocate storage for the new call list
	psd_filter_call_list_t *newlist = psd_filter_call_list_create();
	if (newlist == NULL) {
		return NULL;
	}
	
	// Initialize the variable argument list
	va_list ap;
	va_start(ap, procedure);
	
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
		
		// Retrieve the filter typedefinition from the type manager
		psd_filter_type_t *type = psd_filter_tm_search(tm, name);
		
		// Validate the sublist based using the type->validate method
		if (type->validate(sublist) == -1) {
			result = -1;
			break;
		}
		
		
		/***** THIS FUNCTION IS INCOMPLETE!!! *****/
		
		
		// Increment the index
		index++;
		
	} while ((position = param_list_next(position)));
	
	// Check to see if any error occured
	if (result == -1) {
		
		/***** THIS BLOCK IS INCOMPLETE!!! *****/
		
		
		
	}
	
	return newlist;
}



