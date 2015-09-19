#define _GNU_SOURCE

#include <jansson.h>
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

static int psd_param_list_type_validate_param_list_custom(const param_list_type_t *type, const param_list_t *list) {
	
	// This method is needed to correct the param list (which was read as is without any type checking) if an PARAM_VALUE_INT was read for an entry that was specified in type as a PARAM_VALUE_REAL
	
	// Check that type & list are not NULL
	if (type == NULL || list == NULL) {
		return -1;
	}
	
	// Check that type & list are not zero in size
	if (param_list_type_size(type) == 0 || param_list_size(list) == 0) {
		return -1;
	}
	
	// Step through type and search list to see if an entry exists for each key value pair found in type
	param_list_type_p *position = param_list_type_first(type);
	int result = 0;
	do {
		const char *key = param_list_type_get_key(position);
		PARAM_VALUE_TYPE valuetype = param_list_type_get_valuetype(position);
		param_t *param;
		if ((param = param_list_get_param_for_key(list, key)) == NULL) {
			result = -1;
			break;
		}
		
		if (param_type(param) != valuetype) {
			if (valuetype == PARAM_VALUE_REAL && param_type(param) == PARAM_VALUE_INT) {
				
				double realvalue = param_get_int(param, NULL);
				if (param_set_value(param, key, PARAM_VALUE_REAL, &realvalue, sizeof(double), free) == -1) {
					result = -1;
					break;
				}
			}
		}
	
	} while ((position = param_list_type_next(position)));
	
	if (result == -1) {
		return -1;
	} else {
		return 0;
	}
}

struct psd_datarange_t psd_datarange_json_build_via_param_list(param_list_tm_t *tm, fm_manager_t *fm, const char *path, param_list_t **list, int *err) {
	
	struct psd_datarange_t error_val = {NAN, NAN, NAN, NAN, -1, 0};
	
	// Check that tm, fm, & path are not NULL
	if (tm == NULL || fm == NULL || path == NULL) {
		if (err) { *err = -1; }
		return error_val;
	}
	
	// Create the file reference
	fm_fileref_t *file = fm_manager_create_fileref_active(fm, path, FM_FILE_READ);
	if (file == NULL) {
		if (err) { *err = -2; }
		return error_val;
	}
	
	// Define a parameter list type via the type manager
	param_list_tm_define_type(tm, "DataRange", "Extended Range?", PARAM_VALUE_BOOL, "WPOS", PARAM_VALUE_INT, "XOR", PARAM_VALUE_REAL, "XINC", PARAM_VALUE_REAL, "YOR", PARAM_VALUE_REAL, "YINC", PARAM_VALUE_REAL, NULL);
	
	// Build a parameter list from the data range file using the defined parameter type
	param_list_t *newlist = param_json_build_list_for_type(tm, "DataRange", fm_fileref_stream(file));
	if (newlist == NULL) {
		if (err) { *err = -3; }
		return error_val;
	}
	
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
	
	if (err) { *err = 0; }
	return range;
}

/***** New Data & Settings Processing Function Declarations *****/

int define_json_param_types(param_list_tm_t *tm) {
	
	// Define the Acquisition Settings Type
	param_list_tm_define_type(tm, "Acquisition Settings", "Post-Trigger Time", PARAM_VALUE_REAL, "Pre-Trigger Time", PARAM_VALUE_REAL, "Resolution", PARAM_VALUE_STRING, "Threshold", PARAM_VALUE_REAL, "Threshold Unit", PARAM_VALUE_STRING, "Timebase", PARAM_VALUE_INT, "Trigger\nTime Unit", PARAM_VALUE_STRING, "Trigger Direction", PARAM_VALUE_STRING, "Trigger Source", PARAM_VALUE_STRING, NULL);
	
	// Define the Block Data Settings Type
	param_list_tm_define_type(tm, "Block Data Settings", "Time Unit", PARAM_VALUE_STRING, "Voltage Unit", PARAM_VALUE_STRING, NULL);
	
	// Define the Channel Info Type
	param_list_tm_define_type(tm, "Channel Info", "Analog Offset", PARAM_VALUE_REAL, "Channel", PARAM_VALUE_STRING, "Coupling", PARAM_VALUE_STRING, "Offset Unit", PARAM_VALUE_STRING, "Range", PARAM_VALUE_STRING, NULL);
	
	// Define the Interpolation Settings Type
	param_list_tm_define_type(tm, "Interpolation Settings", "Interpolate?", PARAM_VALUE_BOOL, "Interval", PARAM_VALUE_REAL, "Time Unit", PARAM_VALUE_STRING, "Window Size", PARAM_VALUE_INT, NULL);
	
	return 0;
}

double convert_voltage_unit_string_to_double(const char *unit_s) {
	
	// Check that unit_s is not NULL
	if (unit_s == NULL) {
		return NAN;
	}
	
	double unit = NAN;
	if (strcmp(unit_s, "V") == 0) {
		unit = 1.0;
	} else if (strcmp(unit_s, "mV") == 0) {
		unit = 0.001;
	}
	
	return unit;
}

double convert_time_unit_string_to_double(const char *unit_s) {
	
	// Check that unit_s is not NULL
	if (unit_s == NULL) {
		return NAN;
	}
	
	double unit = NAN;
	if (strcmp(unit_s, "sec") == 0) {
		unit = 1.0;
	} else if (strcmp(unit_s, "ms") == 0) {
		unit = 0.001;
	} else if (strcmp(unit_s, "μs") == 0) {
		unit = 0.000001;
	} else if (strcmp(unit_s, "ns") == 0) {
		unit = 0.000000001;
	}
	
	return unit;
}

double convert_range_string_to_double(const char *range_s) {
	
	// Check that range_s is not NULL
	if (range_s == NULL) {
		return NAN;
	}
	
	// Analyze the range string
	double range = NAN;
	if (strcmp(range_s, "10 mV") == 0) {
		range = 0.01;
	} else if (strcmp(range_s, "20 mV") == 0) {
		range = 0.02;
	} else if (strcmp(range_s, "50 mV") == 0) {
		range = 0.05;
	} else if (strcmp(range_s, "100 mV") == 0) {
		range = 0.1;
	} else if (strcmp(range_s, "200 mV") == 0) {
		range = 0.2;
	} else if (strcmp(range_s, "500 mV") == 0) {
		range = 0.5;
	} else if (strcmp(range_s, "1 V") == 0) {
		range = 1.0;
	} else if (strcmp(range_s, "2 V") == 0) {
		range = 2.0;
	} else if (strcmp(range_s, "5 V") == 0) {
		range = 5.0;
	} else if (strcmp(range_s, "10 V") == 0) {
		range = 10.0;
	} else if (strcmp(range_s, "20 V") == 0) {
		range = 20.0;
	}
	
	return range;
}

int convert_resolution_string_to_adc_max(const char *resolution_s, int16_t *adc_max) {
	
	// Check that resolution string and adc_max are not NULL
	if (resolution_s == NULL || adc_max == NULL) {
		return -1;
	}
	
	int16_t retval;
	if (strcmp(resolution_s, "8-bit") == 0) {
		retval = 32512;
	} else if (strcmp(resolution_s, "12-bit") == 0) {
		retval = 32767;
	} else if (strcmp(resolution_s, "14-bit") == 0) {
		retval = 32767;
	} else if (strcmp(resolution_s, "15-bit (max. 2 ch.)") == 0) {
		retval = 32767;
	} else if (strcmp(resolution_s, "16-bit (max. 1 ch.)") == 0) {
		retval = 32767;
	} else {
		return -1;
	}
	
	*adc_max = retval;
	
	return 0;
}

/***** Data Bundle Object Declarations *****/

struct psd_databundle_t {
	double t0;
	double dt;
	double unit;
	size_t size;
	const char **hexdata;
	json_t *json_bundle;
	size_t ref_count;
};

static void psd_databundle_dtor(psd_databundle_t *bundle) {
	
	free(bundle->hexdata);
	json_decref(bundle->json_bundle);
	free(bundle);
}

psd_databundle_t *psd_databundle_create(FILE *stream) {
	
	// Check that stream is not NULL
	if (stream == NULL) {
		return NULL;
	}
	
	// Decode the data from the file stream
	json_t *json_bundle;
	if ((json_bundle = json_loadf(stream, 0, NULL)) == NULL) {
		return NULL;
	}
	
	// Get the data array and check its size
	json_t *data_array;
	if ((data_array = json_object_get(json_bundle, "ADC Value Bundle")) == NULL || json_is_array(data_array) == 0) {
		json_decref(json_bundle);
		return NULL;
	}
	size_t array_size = json_array_size(data_array);
	
	// Find & check the remaining bundle parameters
	json_t *t0_j, *dt_j, *unit_j;
	if ((t0_j = json_object_get(json_bundle, "T0")) == NULL || json_is_number(t0_j) == 0) {
		json_decref(json_bundle);
		return NULL;
	}
	if ((dt_j = json_object_get(json_bundle, "dT")) == NULL || json_is_number(dt_j) == 0) {
		json_decref(json_bundle);
		return NULL;
	}
	if ((unit_j = json_object_get(json_bundle, "Time Unit")) == NULL || json_is_string(unit_j) == 0) {
		json_decref(json_bundle);
		return NULL;
	}
	
	// Analyze the unit string
	double unit = convert_time_unit_string_to_double(json_string_value(unit_j));
	if (unit == NAN) {
		json_decref(json_bundle);
		return NULL;
	}
	
	// Allocate storage for the new data bundle object
	psd_databundle_t *bundle = malloc(sizeof(psd_databundle_t));
	
	// Initialize the members
	bundle->t0 = json_number_value(t0_j);
	bundle->dt = json_number_value(dt_j);
	bundle->unit = unit;
	bundle->size = array_size;
	bundle->json_bundle = json_bundle;
	bundle->ref_count = 1;
	
	// Allocate storage for the hexdata array
	if ((bundle->hexdata = calloc(array_size, sizeof(char *))) == NULL) {
		json_decref(json_bundle);
		free(bundle);
		return NULL;
	}
	
	// Find the pointer of each string entry and store it in the hexdata array
	for (size_t i = 0; i < array_size; i++) {
		json_t *array_pos = json_array_get(data_array, i);
		bundle->hexdata[i] = json_string_value(array_pos);
		if (bundle->hexdata[i] == NULL) {
			json_decref(json_bundle);
			psd_databundle_dtor(bundle);
			return NULL;
		}
	}
	
	return bundle;
}

psd_databundle_t *psd_databundle_incref(psd_databundle_t *bundle) {
	
	// Check that bundle is not NULL
	if (bundle == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return type
	bundle->ref_count++;
	return bundle;
}

void psd_databundle_decref(psd_databundle_t *bundle) {
	
	// Check that bundle is not NULL
	if (bundle == NULL) {
		return;
	}
	
	// Decrement the ref_count and call the destructor if ref_count == 0
	if (--bundle->ref_count == 0) {
		psd_databundle_dtor(bundle);
	}
}

size_t psd_databundle_size(psd_databundle_t *bundle) {
	return bundle->size;
}

const char *psd_databundle_get_hexdata(psd_databundle_t *bundle, size_t index) {
	
	// Check that bundle is not NULL
	if (bundle == NULL) {
		return NULL;
	}
	
	// Check that index is not outside the bounds of the bundle's hexdata
	if (index > (bundle->size - 1)) {
		return NULL;
	}
	
	return bundle->hexdata[index];
}

int psd_databundle_print(const psd_databundle_t *bundle, FILE *stream) {
	
	// Check that bundle is not NULL
	if (bundle == NULL) {
		return -1;
	}
	
	fprintf(stream, "t0: %.10e\n", bundle->t0);
	fprintf(stream, "dt: %.10e\n", bundle->dt);
	fprintf(stream, "unit: %.10e\n", bundle->unit);
	fprintf(stream, "size: %zu\n", bundle->size);
	for (size_t i = 0; i < bundle->size; i++) {
		fprintf(stream, "  [%zu]: %p\n", i, bundle->hexdata[i]);
	}
	fprintf(stream, "json_bundle: %p\n", bundle->json_bundle);
	fprintf(stream, "ref_count: %zu\n", bundle->ref_count);
	
	return 0;
}

point_list_t *psd_databundle_convert_hexdata_to_point_list(psd_databundle_t *bundle, size_t index, const char *delim, double range, double analog_offset, int16_t adc_max, double t_unit, double v_unit) {
	
	// Check that bundle is not NULL
	if (bundle == NULL) {
		return NULL;
	}
	
	// Check that index is not outside the bounds of the bundle's hexdata and that a NULL pointer is not stored there
	if (index > (bundle->size - 1) || bundle->hexdata[index] == NULL) {
		return NULL;
	}
	
	// Create a new point list object
	point_list_t *list = point_list_create();
	if (list == NULL) {
		return NULL;
	}
	
	// Create a copy of the hexdata for strtok to parse
	char *hexdata;
	if (asprintf(&hexdata, "%s", bundle->hexdata[index]) == -1) {
		point_list_decref(list);
		return NULL;
	}
	
	// Parse the hexdata string to convert hex values to doubles and calculate the corresponding point values
	char *token = strtok(hexdata, delim);
	double x_value = (bundle->t0 * bundle->unit) / t_unit;
	do {
		// Calculate the y-value from the hexdata
		int16_t raw_adc = strtol(token, NULL, 16);
		double y_value = (range * ((double) raw_adc / adc_max) - analog_offset) / v_unit;
		
		// Create a new point and insert it into list
		point_t *newpoint = point_create(x_value, y_value);
		if (newpoint == NULL || point_list_ins_next(list, point_list_last(list), newpoint) == -1)  {
			point_list_decref(list);
			return NULL;
		}
		
		// Calculat the next x-value
		x_value += (bundle->dt * bundle->unit) / t_unit;
		
	} while ((token = strtok(NULL, delim)) != NULL);
	
	// Cleanup
	free(hexdata);
	
	return list;
}


/***** Pulse Filter Type Object Definitions *****/

struct psd_filter_type_t {
	char *name;
	psd_filter_method_f method;
	param_list_type_t *param_type;
	size_t input_num;
	size_t ref_count;
};

psd_filter_type_t *psd_filter_type_create(const char *name, psd_filter_method_f method, param_list_type_t *param_type, size_t input_num) {
	
	// Check that name, method, & param_type are not NULL
	if (name == NULL || method == NULL || param_type == NULL) {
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

psd_filter_type_t *psd_filter_type_incref(psd_filter_type_t *type) {
	
	// Check that type is not NULL
	if (type == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return type
	type->ref_count++;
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


/***** Pulse Filter Method Function Definintions *****/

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
	point_list_t *data = **inputs;
	
	if (new == true) {
		*output = pulse_moving_window_average_new(data, wsize);
	} else {
		*output = pulse_moving_window_average(data, wsize);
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
	point_list_t *data2 = **(inputs + 1);
	
	if (new == true) {
		*output = pulse_add_new(data1, data2);
	} else {
		*output = pulse_add(data1, data2);
	}
	
	if (*output == NULL) {
		return -1;
	} else {
		return 0;
	}
}

static int psd_filter_method_subtract(param_list_t *params, point_list_t ***inputs, point_list_t **output, bool new) {
	
	// Get the two inputs
	point_list_t *data1 = **inputs;
	point_list_t *data2 = **(inputs + 1);
	
	if (new == true) {
		*output = pulse_subtract_new(data1, data2);
	} else {
		*output = pulse_subtract(data1, data2);
	}
	
	if (*output == NULL) {
		return -1;
	} else {
		return 0;
	}
}

static int psd_filter_method_multiply(param_list_t *params, point_list_t ***inputs, point_list_t **output, bool new) {
	
	// Get the two inputs
	point_list_t *data1 = **inputs;
	point_list_t *data2 = **(inputs + 1);
	
	if (new == true) {
		*output = pulse_multiply_new(data1, data2);
	} else {
		*output = pulse_multiply(data1, data2);
	}
	
	if (*output == NULL) {
		return -1;
	} else {
		return 0;
	}
}

static int psd_filter_method_divide(param_list_t *params, point_list_t ***inputs, point_list_t **output, bool new) {
	
	// Get the two inputs
	point_list_t *data1 = **inputs;
	point_list_t *data2 = **(inputs + 1);
	
	if (new == true) {
		*output = pulse_divide_new(data1, data2);
	} else {
		*output = pulse_divide(data1, data2);
	}
	
	if (*output == NULL) {
		return -1;
	} else {
		return 0;
	}
}

static int psd_filter_method_add_value(param_list_t *params, point_list_t ***inputs, point_list_t **output, bool new) {
	
	// Get the value parameter from the parameter list
	double value = param_list_get_real(params, "value");
	if (isnan(value)) {
		return -1;
	}
	
	// Get the single input
	point_list_t *data = **inputs;
	
	if (new == true) {
		*output = pulse_add_value_new(data, value);
	} else {
		*output = pulse_add_value(data, value);
	}
	
	if (*output == NULL) {
		return -1;
	} else {
		return 0;
	}
}

static int psd_filter_method_multiply_value(param_list_t *params, point_list_t ***inputs, point_list_t **output, bool new) {
	
	// Get the value parameter from the parameter list
	double value = param_list_get_real(params, "value");
	if (isnan(value)) {
		return -1;
	}
	
	// Get the single input
	point_list_t *data = **inputs;
	
	if (new == true) {
		*output = pulse_multiply_value_new(data, value);
	} else {
		*output = pulse_multiply_value(data, value);
	}
	
	if (*output == NULL) {
		return -1;
	} else {
		return 0;
	}
}

static int psd_filter_method_differentiate(param_list_t *params, point_list_t ***inputs, point_list_t **output, bool new) {
	
	// Get the single input
	point_list_t *data = **inputs;
	
	if (new == true) {
		*output = pulse_differentiate_new(data);
	} else {
		*output = pulse_differentiate(data);
	}
	
	if (*output == NULL) {
		return -1;
	} else {
		return 0;
	}
}

static int psd_filter_method_integrate(param_list_t *params, point_list_t ***inputs, point_list_t **output, bool new) {
	
	// Get the single input
	point_list_t *data = **inputs;
	
	if (new == true) {
		*output = pulse_integrate_new(data);
	} else {
		*output = pulse_integrate(data);
	}
	
	if (*output == NULL) {
		return -1;
	} else {
		return 0;
	}
}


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

size_t psd_filter_type_list_size(const psd_filter_type_list_t *list) {
	return llist_size(list->types);
}

psd_filter_type_list_p *psd_filter_type_list_first(const psd_filter_type_list_t *list) {
	return (psd_filter_type_list_p *) llist_head(list->types);
}

psd_filter_type_list_p *psd_filter_type_list_next(const psd_filter_type_list_p *position) {
	return (psd_filter_type_list_p *) llist_next((llist_element_t *) position);
}

psd_filter_type_list_p *psd_filter_type_list_last(const psd_filter_type_list_t *list) {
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


/***** Pulse Filter Call Object Definitions *****/

struct psd_filter_call_t {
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
	
	// Check that type & params are not NULL
	if (type == NULL || params == NULL) {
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
	
	// Allocate storage for & initialize the inputs list
	if((call->inputs = malloc(type->input_num * sizeof(point_list_t *))) == NULL) {
		psd_filter_call_dtor(call);
		return NULL;
	}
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

int psd_filter_call_print_with_padding(const psd_filter_call_t *call, FILE *stream, const char *pad) {
	
	// Check that call, stream, & pad are not NULL
	if (call == NULL || stream == NULL || pad == NULL) {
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
	fprintf(stream, "%sValue of output_refname: %s\n", pad, call->output_refname ? call->output_refname : "No value assigned!");
	fprintf(stream, "%sValue of ref_count: %zu\n", pad, call->ref_count);
	
	return 0;
}


/***** Pulse Filter Call List Object Definitions *****/

struct psd_filter_call_list_t {
	llist_t *calls;
	param_list_type_t *output_keys;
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
	
	// Create a param_list_type_t object for output_keys
	if ((list->output_keys = param_list_type_create("psd_filter_call_list_output_keys")) == NULL) {
		llist_decref(list->calls);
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
		param_list_type_decref(list->output_keys);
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
	
	// Check that position is not NULL before returning
	if (position == NULL) {
		return NULL;
	} else {
		return psd_filter_call_list_get_call(position);
	}
}

param_list_type_t *psd_filter_call_list_get_output_keys(const psd_filter_call_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return NULL;
	}
	
	return list->output_keys;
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
		
		// Call the method found for the call's type
		if (call->type->method(call->params, call->inputs, &call->output, call->new) == -1) {
			result = -1;
			break;
		}
		
		// Update the value of output_list
		output_list = call->output;
		
		// If an output_refname string is found in the call object, add the output of the call to the output_params list (if it exists!)
		if (output_params != NULL) {
			if (call->output_refname != NULL) {
				if (param_list_set_value(output_params, call->output_refname, PARAM_VALUE_OBJECT, call->output, sizeof(point_list_t *), point_list_decref_void) == -1) {
					result = -1;
					break;
				}
				point_list_incref(call->output);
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
		fprintf(stream, "Error: There are no calls stored in the list!\n");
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
	
	// Initialize the special datainput filter
	if (psd_filter_tm_define_type(self, "datainput", psd_filter_method_datainput, NULL, 1) == -1) {
		return -1;
	}
	param_list_type_t *type = param_list_tm_search(self->param_tm, "datainput_params");
	if (param_list_type_kvp_set_valuetype(param_list_type_get_kvp_for_key(type, "Input1"), PARAM_VALUE_STRING) == -1) {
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
	
	// Initialize the subtraction filter
	if (psd_filter_tm_define_type(self, "psd_filter_subtract", psd_filter_method_subtract, NULL, 2) == -1) {
		return -1;
	}
	
	// Initialize the multiply filter
	if (psd_filter_tm_define_type(self, "psd_filter_multiply", psd_filter_method_multiply, NULL, 2) == -1) {
		return -1;
	}
	
	// Initialize the divide filter
	if (psd_filter_tm_define_type(self, "psd_filter_divide", psd_filter_method_divide, NULL, 2) == -1) {
		return -1;
	}
	
	// Initialize the add value filter
	if (param_list_tm_define_type(self->param_tm, "psd_filter_add_value_params", "value", PARAM_VALUE_REAL, NULL) == -1) {
		return -1;
	}
	if (psd_filter_tm_define_type(self, "psd_filter_add_value", psd_filter_method_add_value, "psd_filter_add_value_params", 1) == -1) {
		return -1;
	}
	
	// Initialize the multiply value filter
	if (param_list_tm_define_type(self->param_tm, "psd_filter_multiply_value_params", "value", PARAM_VALUE_REAL, NULL) == -1) {
		return -1;
	}
	if (psd_filter_tm_define_type(self, "psd_filter_multiply_value", psd_filter_method_multiply_value, "psd_filter_multiply_value_params", 1) == -1) {
		return -1;
	}
	
	// Initialize the differentiate filter
	if (psd_filter_tm_define_type(self, "psd_filter_differentiate", psd_filter_method_differentiate, NULL, 1) == -1) {
		return -1;
	}
	
	// Initialize the integrate filter
	if (psd_filter_tm_define_type(self, "psd_filter_integrate", psd_filter_method_integrate, NULL, 1) == -1) {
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
	
	// Check that tm is not NULL
	if (tm == NULL) {
		return NULL;
	}
	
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
	
	// Check that tm, procedure, & data_inputs are not NULL
	if (tm == NULL || procedure == NULL || data_inputs == NULL) {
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
		
		// Validate & correct the sublist using the param_type information
		if (psd_param_list_type_validate_param_list_custom(type->param_type, sublist) != 0) {
			result = -1;
			break;
		}
		
		// Create a new filter call object
		psd_filter_call_t *call = psd_filter_call_create(type, sublist);
		if (call == NULL) {
			result = -1;
			break;
		}
		
		// If the sublist contains an output reference name, increment call->link_count and add the string to the call object & to the call list's output_keys
		char *output_refname;
		if ((output_refname = param_list_get_string(sublist, "Output")) != NULL) {
			call->link_count++;
			if(asprintf(&call->output_refname, "%s", output_refname) == -1 || param_list_type_add_kvp(filterlist->output_keys, output_refname, PARAM_VALUE_POINTER, NULL)) {
				psd_filter_call_decref(call);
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
			
			// Retrieve the pointer value stored in data_inputs under the key contained in lookup and set it to the call's output
			int err;
			point_list_t *data_input = (point_list_t *) param_list_get_object(data_inputs, lookup, &err);
			if (err == -1) {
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
				free(lookup_string);
				if (err == -1) {
					input_result = -1;
					break;
				}
				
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


/***** Pulse Trigger Type Object Definitions *****/

struct psd_trigger_type_t {
	char *name;
	psd_trigger_method_f method;
	param_list_type_t *param_type;
	size_t data_num;
	size_t ref_count;
};

psd_trigger_type_t *psd_trigger_type_create(const char *name, psd_trigger_method_f method, param_list_type_t *param_type, size_t data_num) {
	
	// Check that name, method, & param_type are not NULL
	if (name == NULL || method == NULL || param_type == NULL) {
		return NULL;
	}
	
	// Allocate storage for the new type object
	psd_trigger_type_t *type = malloc(sizeof(psd_trigger_type_t));
	
	// Initialize default members
	type->method = method;
	type->param_type = param_list_type_incref(param_type);
	type->data_num = 1 + data_num;
	type->ref_count = 1;
	
	// Allocate storage for name & copy the string
	if (asprintf(&type->name, "%s", name) == -1) {
		free(type);
		return NULL;
	}
	
	return type;
}

psd_trigger_type_t *psd_trigger_type_incref(psd_trigger_type_t *type) {
	
	// Check that type is not NULL
	if (type == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return type
	type->ref_count++;
	return type;
}



static void psd_trigger_type_dtor(void *self_) {
	
	psd_trigger_type_t *self = (psd_trigger_type_t *) self_;
	if (self != NULL) {
		free(self->name);
		param_list_type_decref(self->param_type);
		free(self);
	}
}

void psd_trigger_type_decref(psd_trigger_type_t *type) {
	
	// Check that type is not NULL
	if (type == NULL) {
		return;
	}
	
	// Decrement the ref_count and call the destructor if ref_count == 0
	if (--type->ref_count == 0) {
		psd_trigger_type_dtor(type);
	}
}


/***** Pulse Trigger Method Function Definintions *****/

static int psd_trigger_method_datainput(param_list_t *params, point_list_t **data, point_list_p **begin, point_list_p **end) {
	
	// This function does nothing
	
	return 0;
}

static int psd_trigger_method_switchdata(param_list_t *params, point_list_t **data, point_list_p **begin, point_list_p **end) {
	
	// Check that begin is not pointing to NULL
	if (*begin == NULL) {
		*end = NULL;
		return 0;
	}
	
	// Get the x-value that begin is pointing to
	double xval = point_list_get_point_x(*begin);
	
	// Find the corresponding position in the list contained at data[1];
	if ((*end = pulse_get_point_for_xval(*(data + 1), xval)) == NULL) {
		return -1;
	}
	
	return 0;
}

static int psd_trigger_method_continue_n_points(param_list_t *params, point_list_t **data, point_list_p **begin, point_list_p **end) {
	
	// Get the n parameter from the parameter list
	int err;
	size_t n = param_list_get_int(params, "n", &err);
	if (err == -1) {
		return -1;
	}
	
	*end = pulse_trigger_continue_n_points(*begin, n);
	
	return 0;
}

static int psd_trigger_method_end(param_list_t *params, point_list_t **data, point_list_p **begin, point_list_p **end) {
	
	*end = NULL;
	
	return 0;
}

static int psd_trigger_method_leading_edge(param_list_t *params, point_list_t **data, point_list_p **begin, point_list_p **end) {
	
	// Get the threshold parameter from the parameter list
	double threshold = param_list_get_real(params, "threshold");
	if (isnan(threshold)) {
		return -1;
	}
	
	*end = pulse_trigger_leading_edge(*begin, threshold);
	
	return 0;
}

static int psd_trigger_method_falling_edge(param_list_t *params, point_list_t **data, point_list_p **begin, point_list_p **end) {
	
	
	// Get the threshold parameter from the parameter list
	double threshold = param_list_get_real(params, "threshold");
	if (isnan(threshold)) {
		return -1;
	}
	
	*end = pulse_trigger_falling_edge(*begin, threshold);
	
	return 0;
}

static int psd_trigger_method_zero_crossing(param_list_t *params, point_list_t **data, point_list_p **begin, point_list_p **end) {
	
	*end = pulse_trigger_zero_crossing(*begin);
	
	return 0;
}

static int psd_trigger_method_slope(param_list_t *params, point_list_t **data, point_list_p **begin, point_list_p **end) {
	
	
	/***** THIS FUNCTION IS INCOMPLETE! *****/
	*end = *begin;
	
	
	return 0;
}


/***** Pulse Trigger Type List Object Definitions *****/

struct psd_trigger_type_list_t {
	llist_t *types;
	size_t ref_count;
};

static void psd_trigger_type_list_dtor(void *self) {
	psd_trigger_type_decref((psd_trigger_type_t *) self);
}

psd_trigger_type_list_t *psd_trigger_type_list_create() {
	
	// Allocate storage for the new type list object
	psd_trigger_type_list_t *list = malloc(sizeof(psd_trigger_type_list_t));
	if (list == NULL) {
		return NULL;
	}
	
	// Initialize default members
	list->ref_count = 1;
	
	// Create an llist_t object for types, if unsuccesful destroy list and return NULL
	if ((list->types = llist_create(psd_trigger_type_list_dtor)) == NULL) {
		free(list);
		return NULL;
	}
	
	return list;
}

psd_trigger_type_list_t *psd_trigger_type_list_incref(psd_trigger_type_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return list
	list->ref_count++;
	return list;
}

void psd_trigger_type_list_decref(psd_trigger_type_list_t *list) {
	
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

size_t psd_trigger_type_list_size(const psd_trigger_type_list_t *list) {
	return llist_size(list->types);
}

psd_trigger_type_list_p *psd_trigger_type_list_first(const psd_trigger_type_list_t *list) {
	return (psd_trigger_type_list_p *) llist_head(list->types);
}

psd_trigger_type_list_p *psd_trigger_type_list_next(const psd_trigger_type_list_p *position) {
	return (psd_trigger_type_list_p *) llist_next((llist_element_t *) position);
}

psd_trigger_type_list_p *psd_trigger_type_list_last(const psd_trigger_type_list_t *list) {
	return (psd_trigger_type_list_p *) llist_tail(list->types);
}

int psd_trigger_type_list_ins_next(psd_trigger_type_list_t *list, psd_trigger_type_list_p *position, psd_trigger_type_t *type) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_ins_next(list->types, element, type);
}

int psd_trigger_type_list_rem_next(psd_trigger_type_list_t *list, psd_trigger_type_list_p *position, psd_trigger_type_t **type) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_rem_next(list->types, element, (void **) type);
}

int psd_trigger_type_list_del_next(psd_trigger_type_list_t *list, psd_trigger_type_list_p *position) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_del_next(list->types, element);
}

psd_trigger_type_t *psd_trigger_type_list_get_type(psd_trigger_type_list_p *position) {
	llist_element_t *element = (llist_element_t *) position;
	return (psd_trigger_type_t *) llist_data(element);
}


/***** Pulse Trigger Call Object Definitions *****/

struct psd_trigger_call_t {
	psd_trigger_type_t *type;
	param_list_t *params;
	point_list_t **data;
	point_list_p **begin;
	point_list_p *end;
	char *output_refname;
	size_t ref_count;
};

static void psd_trigger_call_dtor(void *self_) {
	
	psd_trigger_call_t *self = (psd_trigger_call_t *) self_;
	
	if (self != NULL) {
		
		for (size_t i = 0; i < self->type->data_num; i++) {
			point_list_decref(*(self->data + i));
		}
		
		psd_trigger_type_decref(self->type);
		param_list_decref(self->params);
		
		free(self->data);
		
		free(self->output_refname);
		free(self);
	}
}

psd_trigger_call_t *psd_trigger_call_create(psd_trigger_type_t *type, param_list_t *params) {
	
	// Check that type & params are not NULL
	if (type == NULL || params == NULL) {
		return NULL;
	}
	
	// Allocate storage for the new call object
	psd_trigger_call_t *call = malloc(sizeof(psd_trigger_call_t));
	
	// Initialize default members
	call->type = psd_trigger_type_incref(type);
	call->params = param_list_incref(params);
	call->data = NULL;
	call->begin = NULL;
	call->end = NULL;
	call->output_refname = NULL;
	call->ref_count = 1;
	
	// Allocate storgae for & initiailze the data list
	if ((call->data = malloc(type->data_num * sizeof(point_list_t *))) == NULL) {
		psd_trigger_call_dtor(call);
		return NULL;
	}
	for (size_t i = 0; i < type->data_num; i++) {
		*(call->data + i) = NULL;
	}
	
	return call;
}

psd_trigger_call_t *psd_trigger_call_incref(psd_trigger_call_t *call) {
	
	// Check that call is not NULL
	if (call == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return call
	call->ref_count++;
	return call;
}

void psd_trigger_call_decref(psd_trigger_call_t *call) {
	
	// Check that call is not NULL
	if (call == NULL) {
		return;
	}
	
	// Decrement the ref_count and call the destructor if ref_count == 0
	if (--call->ref_count == 0) {
		psd_trigger_call_dtor(call);
	}	
}

int psd_trigger_call_print_with_padding(const psd_trigger_call_t *call, FILE *stream, const char *pad) {
	
	// Check that call, stream, & pad are not NULL
	if (call == NULL || stream == NULL || pad == NULL) {
		return -1;
	}
	
	fprintf(stream, "%sTypename: %s\n", pad, call->type->name);
	fprintf(stream, "%sValue of params pointer: %p\n", pad, call->params);
	fprintf(stream, "%sValue of data pointer: %p\n", pad, call->data);
	fprintf(stream, "%sValue of begin pointer: %p\n", pad, call->begin);
	fprintf(stream, "%sValue of end pointer: %p\n", pad, call->end);
	fprintf(stream, "%sValue of output_refname: %s\n", pad, call->output_refname ? call->output_refname : "No value assigned!");
	fprintf(stream, "%sValue of ref_count: %zu\n", pad, call->ref_count);
	
	return 0;
}


/***** Pulse Trigger Call List Object Definitions *****/

struct psd_trigger_call_list_t {
	llist_t *calls;
	param_list_type_t *output_keys;
	size_t ref_count;
};

static void psd_trigger_call_list_dtor(void *self) {
	psd_trigger_call_decref((psd_trigger_call_t *) self);
}

psd_trigger_call_list_t *psd_trigger_call_list_create() {
	
	// Allocate storage for the new call list object
	psd_trigger_call_list_t *list = malloc(sizeof(psd_trigger_call_list_t));
	if (list == NULL) {
		return NULL;
	}
	
	// Initialize default members
	list->ref_count = 1;
	
	// Create an llist_t object for calls, if unsuccessful destroy list and return NULL
	if ((list->calls = llist_create(psd_trigger_call_list_dtor)) == NULL) {
		free(list);
		return NULL;
	}
	
	// Create a param_list_type_t object for output_keys
	if ((list->output_keys = param_list_type_create("psd_filter_call_list_output_keys")) == NULL) {
		llist_decref(list->calls);
		free(list);
		return NULL;
	}
	
	return list;
}

psd_trigger_call_list_t *psd_trigger_call_list_incref(psd_trigger_call_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return list
	list->ref_count++;
	return list;
}

void psd_trigger_call_list_decref(psd_trigger_call_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return;
	}
	
	// Decrement the ref_count and free the list if ref_count == 0
	if (--list->ref_count == 0) {
		llist_decref(list->calls);
		param_list_type_decref(list->output_keys);
		free(list);
	}
}

size_t psd_trigger_call_list_size(const psd_trigger_call_list_t *list) {
	return llist_size(list->calls);
}

psd_trigger_call_list_p *psd_trigger_call_list_first(const psd_trigger_call_list_t *list) {
	return (psd_trigger_call_list_p *) llist_head(list->calls);
}

psd_trigger_call_list_p *psd_trigger_call_list_next(const psd_trigger_call_list_p *position) {
	return (psd_trigger_call_list_p *) llist_next((llist_element_t *) position);
}

psd_trigger_call_list_p *psd_trigger_call_list_last(const psd_trigger_call_list_t *list) {
	return (psd_trigger_call_list_p *) llist_tail(list->calls);
}

int psd_trigger_call_list_ins_next(psd_trigger_call_list_t *list, psd_trigger_call_list_p *position, psd_trigger_call_t *call) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_ins_next(list->calls, element, call);
}

int psd_trigger_call_list_rem_next(psd_trigger_call_list_t *list, psd_trigger_call_list_p *position, psd_trigger_call_t **call) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_rem_next(list->calls, element, (void **) call);
}

int psd_trigger_call_list_del_next(psd_trigger_call_list_t *list, psd_trigger_call_list_p *position) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_del_next(list->calls, element);
}

psd_trigger_call_t *psd_trigger_call_list_get_call(const psd_trigger_call_list_p *position) {
	llist_element_t *element = (llist_element_t *) position;
	return (psd_trigger_call_t *) llist_data(element);
}

psd_trigger_call_t *psd_trigger_call_list_get_call_for_index(const psd_trigger_call_list_t *list, size_t index) {
	
	psd_trigger_call_list_p *position = psd_trigger_call_list_first(list);
	
	while (index-- > 0) {
		
		if (position == NULL) {
			return NULL;
		}
		position = psd_trigger_call_list_next(position);
	}
	
	// Check that position is not NULL before returning
	if (position == NULL) {
		return NULL;
	} else {
		return psd_trigger_call_list_get_call(position);
	}
}

param_list_type_t *psd_trigger_call_list_get_output_keys(const psd_trigger_call_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return NULL;
	}
	
	return list->output_keys;
}

int psd_trigger_call_list_exec(psd_trigger_call_list_t *list, param_list_t **outputs) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return -1;
	}
	
	// Check that list is not zero in size
	if (psd_trigger_call_list_size(list) == 0) {
		return -1;
	}
	
	// If outputs is not NULL, create a new parameter list object to hold the output reference from calls that will create one
	param_list_t *output_params = NULL;
	if (outputs != NULL) {
		output_params = param_list_create("psd_trigger_call_list_outputs");
		if (output_params == NULL) {
			return -1;
		}
	}
	
	// Step through the list and execute each call object
	psd_trigger_call_list_p *position = psd_trigger_call_list_first(list);
	int result = 0;
	do {
		
		// Get the call object
		psd_trigger_call_t *call = psd_trigger_call_list_get_call(position);
		
		/*
		// Unless this is the datainput trigger, if the begin pointer is NULL, set the end & output_position pointers to NULL and continue to the next cycle
		if (strcmp(call->type->name, "datainput") != 0 && call->begin == NULL) {
			call->end = NULL;
			output_position = NULL;
			continue;
		}
		*/
		
		// Call the method found for the call's type
		if (call->type->method(call->params, call->data, call->begin, &call->end) == -1) {
			result = -1;
			break;
		}
		
		// Update the value of output_list
		//output_position = call->end;
		
		// If an output_refname string is found in the call object, add the output of the call to the output_params list (if it exists!)
		if (output_params != NULL) {
			if (call->output_refname != NULL) {
				if (param_list_set_value(output_params, call->output_refname, PARAM_VALUE_POINTER, &call->end, sizeof(point_list_p *), free) == -1) {
					result = -1;
					break;
				}
			}
		}
		
	} while ((position = psd_trigger_call_list_next(position)));
	
	// Check if any error occured
	if (result == -1) {
		param_list_decref(output_params);
		return -1;
	}
	
	// If outputs is not NULL, dereference & set it to output_params
	if (outputs != NULL) {
		*outputs = output_params;
	}
	
	return 0;
}

int psd_trigger_call_list_print_calls(const psd_trigger_call_list_t *list, FILE *stream) {
	
	// Check that list sand stream are not NULL
	if (list == NULL || stream == NULL) {
		return -1;
	}
	
	// Check to see if list is empty
	if (psd_trigger_call_list_size(list) == 0) {
		fprintf(stream, "Error: There are no calls stored in the list!\n");
		return -1;
	}
	
	// Step through list and print each call
	psd_trigger_call_list_p *position = psd_trigger_call_list_first(list);
	int result = 0;
	size_t index = 0;
	do {
		
		psd_trigger_call_t *call = psd_trigger_call_list_get_call(position);
		
		fprintf(stream, "Entry %zu:\t\t(at address: %p)\n", index, call);
		
		if (psd_trigger_call_print_with_padding(call, stream, "  ") == -1) {
			result = -1;
			break;
		}
		
		index++;
		
	} while ((position = psd_trigger_call_list_next(position)));
	
	return result;
}


/***** Pulse Trigger Type Manager Object Definitions *****/

struct psd_trigger_tm_t {
	psd_trigger_type_list_t *types;
	param_list_tm_t *param_tm;
	size_t ref_count;
};

static void psd_trigger_tm_dtor(psd_trigger_tm_t *self) {
	
	if (self != NULL) {
		psd_trigger_type_list_decref(self->types);
		param_list_tm_decref(self->param_tm);
		free(self);
	}
}

static int psd_trigger_tm_init_trigger_types(psd_trigger_tm_t *self) {
	
	// Initialize the special datainput trigger
	if (psd_trigger_tm_define_type(self, "datainput", psd_trigger_method_datainput, NULL, 0) == -1) {
		return -1;
	}
	param_list_type_t *type = param_list_tm_search(self->param_tm, "datainput_params");
	if (param_list_type_kvp_set_valuetype(param_list_type_get_kvp_for_key(type, "Input"), PARAM_VALUE_STRING) == -1) {
		return -1;
	}
	
	// Initialize the switchdata trigger
	if (param_list_tm_define_type(self->param_tm, "switchdata_params", "Data1", PARAM_VALUE_STRING, NULL) == -1) {
		return -1;
	}
	if (psd_trigger_tm_define_type(self, "switchdata", psd_trigger_method_switchdata, "switchdata_params", 1) == -1) {
		return -1;
	}
	
	// Initiailze the continue_n_points trigger
	if (param_list_tm_define_type(self->param_tm, "psd_trigger_continue_n_points_params", "n", PARAM_VALUE_INT, NULL) == -1) {
		return -1;
	}
	if (psd_trigger_tm_define_type(self, "psd_trigger_continue_n_points", psd_trigger_method_continue_n_points, "psd_trigger_continue_n_points_params", 0) == -1) {
		return -1;
	}
	
	// Initialize the end trigger
	if (psd_trigger_tm_define_type(self, "psd_trigger_end", psd_trigger_method_end, NULL, 0) == -1) {
		return -1;
	}
	
	// Initialize the leading edge trigger
	if (param_list_tm_define_type(self->param_tm, "psd_trigger_leading_edge_params", "threshold", PARAM_VALUE_REAL, NULL) == -1) {
		return -1;
	}
	if (psd_trigger_tm_define_type(self, "psd_trigger_leading_edge", psd_trigger_method_leading_edge, "psd_trigger_leading_edge_params", 0) == -1) {
		return -1;
	}
	
	// Initialize the falling edge trigger
	if (param_list_tm_define_type(self->param_tm, "psd_trigger_falling_edge_params", "threshold", PARAM_VALUE_REAL, NULL) == -1) {
		return -1;
	}
	if (psd_trigger_tm_define_type(self, "psd_trigger_falling_edge", psd_trigger_method_falling_edge, "psd_trigger_falling_edge_params", 0) == -1) {
		return -1;
	}
	
	// Initiailze the zero crossing trigger
	if (psd_trigger_tm_define_type(self, "psd_trigger_zero_crossing", psd_trigger_method_zero_crossing, NULL, 0) == -1) {
		return -1;
	}
	
	// Initialize the slope trigger
	if (param_list_tm_define_type(self->param_tm, "psd_trigger_slope_params", "slope", PARAM_VALUE_REAL, NULL) == -1) {
		return -1;
	}
	if (psd_trigger_tm_define_type(self, "psd_trigger_slope", psd_trigger_method_slope, "psd_trigger_slope_params", 0) == -1) {
		return -1;
	}
	
	
	
	return 0;
}

psd_trigger_tm_t *psd_trigger_tm_create() {
	
	// Allocate storage for the new manager object
	psd_trigger_tm_t *tm = malloc(sizeof(psd_trigger_tm_t));
	if (tm == NULL) {
		return NULL;
	}
	
	// Initialize default members
	tm->ref_count = 1;
	
	// Create a psd_trigger_type_list_t object for types, if unsuccessful destroy list and return NULL
	if ((tm->types = psd_trigger_type_list_create()) == NULL) {
		free(tm);
		return NULL;
	}
	
	// Create a param_list_tm_t object for param_tm, if unsuccesful destroy list and return NULL
	if ((tm->param_tm = param_list_tm_create()) == NULL) {
		psd_trigger_tm_dtor(tm);
		return NULL;
	}
	
	// Initialize the trigger type definitions
	if (psd_trigger_tm_init_trigger_types(tm) == -1) {
		psd_trigger_tm_dtor(tm);
		return NULL;
	}
	
	return tm;
}

psd_trigger_tm_t *psd_trigger_tm_incref(psd_trigger_tm_t *tm) {
	
	// Check that tm is not NULL
	if (tm == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return tm
	tm->ref_count++;
	return tm;
}

void psd_trigger_tm_decref(psd_trigger_tm_t *tm) {
	
	// Check that tm is not NULL
	if (tm == NULL) {
		return;
	}
	
	// Decrement the ref_count and free tm if ref_count == 0
	if (--tm->ref_count == 0) {
		psd_trigger_tm_dtor(tm);
	}
}

param_list_tm_t *psd_trigger_tm_get_param_tm(const psd_trigger_tm_t *tm) {
	
	// Check that tm is not NULL
	if (tm == NULL) {
		return NULL;
	}
	
	return tm->param_tm;
}

int psd_trigger_tm_define_type(psd_trigger_tm_t *tm, const char *name, psd_trigger_method_f method, const char *param_typename, size_t data_num) {
	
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
	psd_trigger_type_t *newtype = psd_trigger_type_create(name, method, param_type, data_num);
	if (newtype == NULL) {
		return -1;
	}
	
	// Generate & add the default trigger parameter to the parameter list type object
	if (param_list_type_add_kvp(param_type, "Trigger", PARAM_VALUE_STRING, NULL) == -1) {
		psd_trigger_type_decref(newtype);
		return -1;
	}
	
	// Generate & add the default input parameter to the parameter list ype object
	// Generate & add the default trigger parameter to the parameter list type object
	if (param_list_type_add_kvp(param_type, "Input", PARAM_VALUE_INT, NULL) == -1) {
		psd_trigger_type_decref(newtype);
		return -1;
	}
	
	// Add the new type to tm
	if (psd_trigger_type_list_ins_next(tm->types, psd_trigger_type_list_last(tm->types), newtype) == -1) {
		psd_trigger_type_decref(newtype);
		return -1;
	}
	
	return 0;
}

psd_trigger_type_t *psd_trigger_tm_search(psd_trigger_tm_t *tm, const char *name) {
	
	// Check that tm & name are not NULL
	if (tm == NULL || name == NULL) {
		return NULL;
	}
	
	// Check to see if the type manager is empty
	if (psd_trigger_type_list_size(tm->types) == 0) {
		return NULL;
	}
	
	// Step through tm->types and search for a type with the corresponding name
	psd_trigger_type_t *search = NULL;
	psd_trigger_type_list_p *position = psd_trigger_type_list_first(tm->types);
	do {
		psd_trigger_type_t *current = psd_trigger_type_list_get_type(position);
		
		if (strcmp(current->name, name) == 0) {
			search = current;
			break;
		}
		
	} while ((position = psd_trigger_type_list_next(position)));
	
	
	return search;
}

psd_trigger_call_list_t *psd_trigger_tm_build_call_list(psd_trigger_tm_t *tm, param_list_t *procedure, param_list_t *data_inputs) {
	
	// Check that tm, procedure, & data_inputs are not NULL
	if (tm == NULL || procedure == NULL || data_inputs == NULL) {
		return NULL;
	}
	
	// Check that procedure & data_inputs are not zero in size
	if (param_list_size(procedure) == 0 || param_list_size(data_inputs) == 0) {
		return NULL;
	}
	
	// Allocate storage for the new trigger list
	psd_trigger_call_list_t *triggerlist = psd_trigger_call_list_create();
	if (triggerlist == NULL) {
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
		
		// Get the name of the trigger
		char *name = param_list_get_string(sublist, "Trigger");
		if (name == NULL) {
			result = -1;
			break;
		}
		
		// Retrieve the trigger type definition from the type manager
		psd_trigger_type_t *type = psd_trigger_tm_search(tm, name);
		if (type == NULL) {
			result = -1;
			break;
		}
		
		// Validate & correct the sublist using the param_type information
		if (psd_param_list_type_validate_param_list_custom(type->param_type, sublist) != 0) {
			result = -1;
			break;
		}
		
		
		// Create a new trigger call object
		psd_trigger_call_t *call = psd_trigger_call_create(type, sublist);
		if (call == NULL) {
			result = -1;
			break;
		}
		
		// If the sublist contains an output reference name, add the string to the call object & to the call's output_keys
		char *output_refname;
		if ((output_refname = param_list_get_string(sublist, "Output")) != NULL) {
			if(asprintf(&call->output_refname, "%s", output_refname) == -1 || param_list_type_add_kvp(triggerlist->output_keys, output_refname, PARAM_VALUE_POINTER, NULL)) {
				psd_trigger_call_decref(call);
				result = -1;
				break;
			}
		}
		
		
		// Connect the trigger call data & begin pointers
		if (strcmp(name, "datainput") == 0) {
			// Handle the special case when the trigger is datainput
			
			// Retrieve the lookup string from the value stored in the sublist
			char *lookup = param_list_get_string(sublist, "Input");
			if (lookup == NULL) {
				psd_trigger_call_decref(call);
				result = -1;
				break;
			}
			
			// Retrieve the pointer value stored in data_inputs under the key contained in lookup and set it to the call output
			int err;
			point_list_t *data_input = (point_list_t *) param_list_get_object(data_inputs, lookup, &err);
			if (err == -1) {
				psd_trigger_call_decref(call);
				result = -1;
				break;
			}
			
			// Connect the data and end pointers
			*call->data = point_list_incref(data_input);
			call->end = point_list_first(data_input);
			
		} else {
			// Handle the normal case for all other triggers
			
			// Get the index for the previous call that needs to be linked to the current input
			int err;
			size_t prev_call_index = param_list_get_int(sublist, "Input", &err);
			if (err == -1) {
				result = -1;
				break;
			}
			
			// Retrieve the previous call that needs to be linked to the input of the current call
			psd_trigger_call_t *prev_call = psd_trigger_call_list_get_call_for_index(triggerlist, prev_call_index);
				if (prev_call == NULL) {
					psd_trigger_call_decref(call);
					result = -1;
					break;
				}
			
			// Connect the data & begin pointers using prev_call
			*call->data = point_list_incref(*prev_call->data);
			call->begin = &prev_call->end;
		
			
			// Connect any other data pointers if needed
			
			int data_result = 0;
			
			for (size_t i = 1; i < type->data_num; i++) {
				
				// Get the lookup string for the entry in data_inputs that needs to be linked to the current data pointer
				char *lookup_key;
				if (asprintf(&lookup_key, "Data%zu", i) == -1) {
					data_result = -1;
					break;
				}
				char *lookup = param_list_get_string(sublist, lookup_key);
				free(lookup_key);
				if (lookup == NULL) {
					data_result = -1;
					break;
				}
				
				// Retrieve the pointer value stored in data_inputs under the key contained in lookup and link it to the current data pointer
				int err;
				point_list_t *data_input = (point_list_t *) param_list_get_object(data_inputs, lookup, &err);
				if (err == -1) {
					data_result = -1;
					break;
				}
				*(call->data + i) = point_list_incref(data_input);
				
			}
			
			// Check if any errors occured within the for loop
			if (data_result == -1) {
				psd_trigger_call_decref(call);
				result = -1;
				break;
			}
			
			
		}

		// Add the call to the call list
		if (psd_trigger_call_list_ins_next(triggerlist, psd_trigger_call_list_last(triggerlist), call) == -1) {
			psd_trigger_call_decref(call);
			result = -1;
			break;
		}
		
		// Increment the index
		index++;
				
	} while ((position = param_list_next(position)));
	
	// Check to see if any error occured
	if (result == -1) {
		psd_trigger_call_list_decref(triggerlist);
		return NULL;
	}
	
	return triggerlist;
}


/***** Pulse Calculation Type Object Definitions *****/

struct psd_calc_type_t {
	char *name;
	psd_calc_method_f method;
	param_list_type_t *param_type;
	size_t input_num;
	size_t pos_input_num;
	size_t ref_count;
};

psd_calc_type_t *psd_calc_type_create(const char *name, psd_calc_method_f method, param_list_type_t *param_type, size_t input_num, size_t pos_input_num) {
	
	// Check that name, method, & param_type are not NULL
	if (name == NULL || method == NULL || param_type == NULL) {
		return NULL;
	}
	
	// Allocate storage for the new type object
	psd_calc_type_t *type = malloc(sizeof(psd_calc_type_t));
	
	// Initialize default members
	type->method = method;
	type->param_type = param_list_type_incref(param_type);
	type->ref_count = 1;
	type->input_num = input_num;
	type->pos_input_num = pos_input_num;
	
	// Allocate storage for name & copy the string
	if (asprintf(&type->name, "%s", name) == -1) {
		free(type);
		return NULL;
	}
	
	return type;
}

psd_calc_type_t *psd_calc_type_incref(psd_calc_type_t *type) {
	
	// Check that type is not NULL
	if (type == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return type
	type->ref_count++;
	return type;
}

static void psd_calc_type_dtor(void *self_) {
	
	psd_calc_type_t *self = (psd_calc_type_t *) self_;
	if (self != NULL) {
		free(self->name);
		param_list_type_decref(self->param_type);
		free(self);
	}
}

void psd_calc_type_decref(psd_calc_type_t *type) {
	
	// Check that type is not NULL
	if (type == NULL) {
		return;
	}
	
	// Decrement the ref_count and call the destructor if ref_count == 0
	if (--type->ref_count == 0) {
		psd_calc_type_dtor(type);
	}
}


/***** Pulse Calculation Method Function Definintions *****/

static int psd_calc_method_value_input(param_list_t *params, double **inputs, point_list_p **positions, double *result) {
	
	// This function does nothing
	
	return 0;
}

static int psd_calc_method_value_declare(param_list_t *params, double **inputs, point_list_p **positions, double *result) {
	
	// Set result to the value stored in the parameter list
	double value = param_list_get_real(params, "value");
	if (isnan(value)) {
		return -1;
	}
	*result = value;
	
	return 0;
}

static int psd_calc_method_add(param_list_t *params, double **inputs, point_list_p **positions, double *result) {
	
	// Add the two inputs
	*result = **(inputs) + **(inputs + 1);
	
	return 0;
}

static int psd_calc_method_subtract(param_list_t *params, double **inputs, point_list_p **positions, double *result) {
	
	// Subtract the two inputs
	*result = **(inputs) - **(inputs + 1);
	
	return 0;
}

static int psd_calc_method_multiply(param_list_t *params, double **inputs, point_list_p **positions, double *result) {
	
	// Multiply the two inputs
	*result = **(inputs) * **(inputs + 1);
	
	return 0;
}

static int psd_calc_method_divide(param_list_t *params, double **inputs, point_list_p **positions, double *result) {
	
	// Divide the two inputs
	*result = **(inputs) / **(inputs + 1);
	
	return 0;
}

static int psd_calc_method_average(param_list_t *params, double **inputs, point_list_p **positions, double *result) {
	
	*result = pulse_calc_average(*(positions), *(positions + 1));
	
	return 0;
}

static int psd_calc_method_integrate(param_list_t *params, double **inputs, point_list_p **positions, double *result) {
	
	*result = pulse_calc_integrate(*(positions), *(positions + 1));
	
	return 0;
}

static int psd_calc_method_integrate_over_baseline(param_list_t *params, double **inputs, point_list_p **positions, double *result) {
	
	*result = pulse_calc_integrate_over_baseline(*(positions), *(positions + 1), **inputs);
	
	return 0;
}

static int psd_calc_method_check_range(param_list_t *params, double **inputs, point_list_p **positions, double *result) {
	
	// Get the two boolean parameters
	bool equals1 = param_list_get_bool(params, "equals1");
	bool equals2 = param_list_get_bool(params, "equals2");
	
	// Check if the 1st input is less than the 2nd input
	if (equals1 == true) {
		if (**inputs <= **(inputs + 1)) {
			*result = -INFINITY;
			return 0;
		}
	} else {
		if (**inputs < **(inputs + 1)) {
			*result = -INFINITY;
			return 0;
		}
	}
	
	// Check if the 2nd input is greater than the 3rd input
	if (equals2 == true) {
		if (**inputs >= **(inputs + 2)) {
			*result = INFINITY;
			return 0;
		}
	} else {
		if (**inputs > **(inputs + 2)) {
			*result = INFINITY;
			return 0;
		}
	}
	
	// Write the value of inputs to the result
	*result = **inputs;
	
	return 0;
}







/***** Pulse Calculation Type List Object Definitions *****/

struct psd_calc_type_list_t {
	llist_t *types;
	size_t ref_count;
};

static void psd_calc_type_list_dtor(void *self) {
	psd_calc_type_decref((psd_calc_type_t *) self);
}

psd_calc_type_list_t *psd_calc_type_list_create() {
	
	// Allocate storage for the new type list object
	psd_calc_type_list_t *list = malloc(sizeof(psd_calc_type_list_t));
	if (list == NULL) {
		return NULL;
	}
	
	// Initialize default members
	list->ref_count = 1;
	
	// Create an llist_t object for types, if unsuccesful destroy list and return NULL
	if ((list->types = llist_create(psd_calc_type_list_dtor)) == NULL) {
		free(list);
		return NULL;
	}
	
	return list;
}

psd_calc_type_list_t *psd_calc_type_list_incref(psd_calc_type_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return list
	list->ref_count++;
	return list;
}

void psd_calc_type_list_decref(psd_calc_type_list_t *list) {
	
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

size_t psd_calc_type_list_size(const psd_calc_type_list_t *list) {
	return llist_size(list->types);
}

psd_calc_type_list_p *psd_calc_type_list_first(const psd_calc_type_list_t *list) {
	return (psd_calc_type_list_p *) llist_head(list->types);
}

psd_calc_type_list_p *psd_calc_type_list_next(const psd_calc_type_list_p *position) {
	return (psd_calc_type_list_p *) llist_next((llist_element_t *) position);
}

psd_calc_type_list_p *psd_calc_type_list_last(const psd_calc_type_list_t *list) {
	return (psd_calc_type_list_p *) llist_tail(list->types);
}

int psd_calc_type_list_ins_next(psd_calc_type_list_t *list, psd_calc_type_list_p *position, psd_calc_type_t *type) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_ins_next(list->types, element, type);
}

int psd_calc_type_list_rem_next(psd_calc_type_list_t *list, psd_calc_type_list_p *position, psd_calc_type_t **type) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_rem_next(list->types, element, (void **) type);
}

int psd_calc_type_list_del_next(psd_calc_type_list_t *list, psd_calc_type_list_p *position) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_del_next(list->types, element);
}

psd_calc_type_t *psd_calc_type_list_get_type(psd_calc_type_list_p *position) {
	llist_element_t *element = (llist_element_t *) position;
	return (psd_calc_type_t *) llist_data(element);
}


/***** Pulse Calculation Call Object Definitions *****/

struct psd_calc_call_t {
	psd_calc_type_t *type;
	param_list_t *params;
	double **inputs;
	point_list_p **positions;
	double result;
	char *output_refname;
	size_t ref_count;
};

static void psd_calc_call_dtor(void *self_) {
	
	psd_calc_call_t *self = (psd_calc_call_t *) self_;
	
	if (self != NULL) {
		psd_calc_type_decref(self->type);
		param_list_decref(self->params);
		free(self->inputs);
		free(self->positions);
		free(self->output_refname);
		free(self);
	}
}

psd_calc_call_t *psd_calc_call_create(psd_calc_type_t *type, param_list_t *params) {
	
	// Check that type & params are not NULL
	if (type == NULL || params == NULL) {
		return NULL;
	}
	
	// Allocate storage for the new call object
	psd_calc_call_t *call = malloc(sizeof(psd_calc_call_t));
	
	
	// Initialize default members
	call->type = psd_calc_type_incref(type);
	call->params = param_list_incref(params);
	call->result = NAN;
	call->output_refname = NULL;
	call->ref_count = 1;
	
	// If type->input_num is not zero, allocate storage for & initialize the inputs list
	if (type->input_num == 0) {
		call->inputs = NULL;
	} else {
		if ((call->inputs = malloc(type->input_num * sizeof(double))) == NULL) {
			psd_calc_call_dtor(call);
			return NULL;
		}
		for (size_t i = 0; i < type->input_num; i++) {
			*(call->inputs + i) = NULL;
		}
	}
	
	// If type->pos_input_num is not zero, allocate storage for & initialize the poositions list
	if (type->pos_input_num == 0) {
		call->positions = NULL;
	} else {
		if ((call->positions = malloc(type->pos_input_num * sizeof(point_list_p *))) == NULL) {
			psd_calc_call_dtor(call);
			return NULL;
		}
		for (size_t i = 0; i < type->pos_input_num; i++) {
			*(call->positions + i) = NULL;
		}
	}
	
	return call;
}

psd_calc_call_t *psd_calc_call_incref(psd_calc_call_t *call) {
	
	// Check that call is not NULL
	if (call == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return call
	call->ref_count++;
	return call;
}

void psd_calc_call_decref(psd_calc_call_t *call) {
	
	// Check that call is not NULL
	if (call == NULL) {
		return;
	}
	
	// Decrement the ref_count and call the destructor if ref_count == 0
	if (--call->ref_count == 0) {
		psd_calc_call_dtor(call);
	}	
}

int psd_calc_call_print_with_padding(const psd_calc_call_t *call, FILE *stream, const char *pad) {
	
	// Check that call, stream, & pad are not NULL
	if (call == NULL || stream == NULL || pad == NULL) {
		return -1;
	}
	
	fprintf(stream, "%sTypename: %s\n", pad, call->type->name);
	fprintf(stream, "%sValue of params pointer: %p\n", pad, call->params);
	fprintf(stream, "%sValue(s) of input pointer(s):\n", pad);
	
	for (size_t i = 0; i < call->type->input_num; i++) {
		double *input_p = *(call->inputs + i);
		fprintf(stream, "%s  Input %zu: %p\t(which points to the value: %.10e)\n", pad, i + 1, input_p, input_p ? *input_p : NAN );
	}
	
	for (size_t i = 0; i < call->type->pos_input_num; i++) {
		point_list_p *pos_p = *(call->positions + i);
		fprintf(stream, "%s  Position %zu: %p\n", pad, i + 1, pos_p);
	}
	
	fprintf(stream, "%sValue of result: %.10e\n", pad, call->result);
	fprintf(stream, "%sValue of output_refname: %s\n", pad, call->output_refname ? call->output_refname : "No value assigned!");
	fprintf(stream, "%sValue of ref_count: %zu\n", pad, call->ref_count);
	
	return 0;
}


/***** Pulse Calculation Call List Object Definitions *****/

struct psd_calc_call_list_t {
	llist_t *calls;
	param_list_type_t *output_keys;
	size_t ref_count;
};

static void psd_calc_call_list_dtor(void *self) {
	psd_calc_call_decref((psd_calc_call_t *) self);
}

psd_calc_call_list_t *psd_calc_call_list_create() {
	
	// Allocate storage for the new call list object
	psd_calc_call_list_t *list = malloc(sizeof(psd_calc_call_list_t));
	if (list == NULL) {
		return NULL;
	}
	
	// Initialize default members
	list->ref_count = 1;
	
	// Create an llist_t object for calls, if unsuccessful destroy list and return NULL
	if ((list->calls = llist_create(psd_calc_call_list_dtor)) == NULL) {
		free(list);
		return NULL;
	}
	
	// Create a param_list_type_t object for output_keys
	if ((list->output_keys = param_list_type_create("psd_calc_call_list_output_keys")) == NULL) {
		llist_decref(list->calls);
		free(list);
		return NULL;
	}
	
	return list;
}

psd_calc_call_list_t *psd_calc_call_list_incref(psd_calc_call_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return list
	list->ref_count++;
	return list;
}

void psd_calc_call_list_decref(psd_calc_call_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return;
	}
	
	// Decrement the ref_count and free the list if ref_count == 0
	if (--list->ref_count == 0) {
		llist_decref(list->calls);
		param_list_type_decref(list->output_keys);
		free(list);
	}
}

size_t psd_calc_call_list_size(const psd_calc_call_list_t *list) {
	return llist_size(list->calls);
}

psd_calc_call_list_p *psd_calc_call_list_first(const psd_calc_call_list_t *list) {
	return (psd_calc_call_list_p *) llist_head(list->calls);
}

psd_calc_call_list_p *psd_calc_call_list_next(const psd_calc_call_list_p *position) {
	return (psd_calc_call_list_p *) llist_next((llist_element_t *) position);
}

psd_calc_call_list_p *psd_calc_call_list_last(const psd_calc_call_list_t *list) {
	return (psd_calc_call_list_p *) llist_tail(list->calls);
}

int psd_calc_call_list_ins_next(psd_calc_call_list_t *list, psd_calc_call_list_p *position, psd_calc_call_t *call) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_ins_next(list->calls, element, call);
}

int psd_calc_call_list_rem_next(psd_calc_call_list_t *list, psd_calc_call_list_p *position, psd_calc_call_t **call) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_rem_next(list->calls, element, (void **) call);
}

int psd_calc_call_list_del_next(psd_calc_call_list_t *list, psd_calc_call_list_p *position) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_del_next(list->calls, element);
}

psd_calc_call_t *psd_calc_call_list_get_call(const psd_calc_call_list_p *position) {
	llist_element_t *element = (llist_element_t *) position;
	return (psd_calc_call_t *) llist_data(element);
}

psd_calc_call_t *psd_calc_call_list_get_call_for_index(const psd_calc_call_list_t *list, size_t index) {
	
	psd_calc_call_list_p *position = psd_calc_call_list_first(list);
	
	while (index-- > 0) {
		
		if (position == NULL) {
			return NULL;
		}
		position = psd_calc_call_list_next(position);
	}
	
	// Check that position is not NULL before returning
	if (position == NULL) {
		return NULL;
	} else {
		return psd_calc_call_list_get_call(position);
	}
}

param_list_type_t *psd_calc_call_list_get_output_keys(const psd_calc_call_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return NULL;
	}
	
	return list->output_keys;
}

double psd_calc_call_list_exec(psd_calc_call_list_t *list, param_list_t **outputs) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return NAN;
	}
	
	// Check that list is not zero in size
	if (psd_calc_call_list_size(list) == 0) {
		return NAN;
	}
	
	// If outputs is not NULL, create a new parameter list object to hold the output reference from calls that will create one
	param_list_t *output_params = NULL;
	if (outputs != NULL) {
		output_params = param_list_create("psd_calc_call_list_outputs");
		if (output_params == NULL) {
			return NAN;
		}
	}
	
	// Step through the list and execute each call object
	psd_calc_call_list_p *position = psd_calc_call_list_first(list);
	int result = 0;
	double output_result = NAN;
	do {
		
		// Get the call object
		psd_calc_call_t *call = psd_calc_call_list_get_call(position);
		
		// Call the method found for the call's type
		if (call->type->method(call->params, call->inputs, call->positions, &call->result) == -1) {
			result = -1;
			break;
		}
		
		// Update the value of output_result
		output_result = call->result;
		
		// If an output_refname string is found in the call object, add the output of the call to the output_params list (if it exists!)
		if (output_params != NULL) {
			if (call->output_refname != NULL) {
				if (param_list_set_value(output_params, call->output_refname, PARAM_VALUE_REAL, &call->result, sizeof(double), free) == -1) {
					result = -1;
					break;
				}
			}
		}
		
	} while ((position = psd_calc_call_list_next(position)));
	
	// Check if any error occured
	if (result == -1) {
		param_list_decref(output_params);
		return NAN;
	}
	
	// If outputs is not NULL, dereference & set it to output_params
	if (outputs != NULL) {
		*outputs = output_params;
	}
	
	return output_result;
}

int psd_calc_call_list_print_calls(const psd_calc_call_list_t *list, FILE *stream) {
	
	// Check that list sand stream are not NULL
	if (list == NULL || stream == NULL) {
		return -1;
	}
	
	// Check to see if list is empty
	if (psd_calc_call_list_size(list) == 0) {
		fprintf(stream, "Error: There are no calls stored in the list!\n");
		return -1;
	}
	
	// Step through list and print each call
	psd_calc_call_list_p *position = psd_calc_call_list_first(list);
	int result = 0;
	size_t index = 0;
	do {
		
		psd_calc_call_t *call = psd_calc_call_list_get_call(position);
		
		fprintf(stream, "Entry %zu:\t\t(at address: %p)\n", index, call);
		
		if (psd_calc_call_print_with_padding(call, stream, "  ") == -1) {
			result = -1;
			break;
		}
		
		index++;
		
	} while ((position = psd_calc_call_list_next(position)));
	
	return result;
}

/***** Pulse Calculation Type Manager Object Definitions *****/

struct psd_calc_tm_t {
	psd_calc_type_list_t *types;
	param_list_tm_t *param_tm;
	size_t ref_count;
};

static void psd_calc_tm_dtor(psd_calc_tm_t *self) {
	
	if (self != NULL) {
		psd_calc_type_list_decref(self->types);
		param_list_tm_decref(self->param_tm);
		free(self);
	}
}

static int psd_calc_tm_init_calc_types(psd_calc_tm_t *self) {
	
	// Initialize the special value_input calc type
	if (psd_calc_tm_define_type(self, "value_input", psd_calc_method_value_input, NULL, 1, 0) == -1) {
		return -1;
	}
	param_list_type_t *type = param_list_tm_search(self->param_tm, "value_input_params");
	if (param_list_type_kvp_set_valuetype(param_list_type_get_kvp_for_key(type, "Input1"), PARAM_VALUE_STRING) == -1) {
		return -1;
	}
	
	// Initialize the value_declare calc type
	if (param_list_tm_define_type(self->param_tm, "value_declare_params", "value", PARAM_VALUE_REAL, NULL) == -1) {
		return -1;
	}
	if (psd_calc_tm_define_type(self, "value_declare", psd_calc_method_value_declare, "value_declare_params", 0, 0) == -1) {
		return -1;
	}
	
	// Initiailze the add calc type
	if (psd_calc_tm_define_type(self, "add", psd_calc_method_add, NULL, 2, 0) == -1) {
		return -1;
	}
	
	// Initiailze the subtract calc type
	if (psd_calc_tm_define_type(self, "subtract", psd_calc_method_subtract, NULL, 2, 0) == -1) {
		return -1;
	}
	
	// Initiailze the multiply calc type
	if (psd_calc_tm_define_type(self, "multiply", psd_calc_method_multiply, NULL, 2, 0) == -1) {
		return -1;
	}
	
	// Initiailze the divide calc type
	if (psd_calc_tm_define_type(self, "divide", psd_calc_method_divide, NULL, 2, 0) == -1) {
		return -1;
	}
	
	// Initialize the average calc type
	if (psd_calc_tm_define_type(self, "psd_calc_average", psd_calc_method_average, NULL, 0, 2) == -1) {
		return -1;
	}
	
	// Initialize the integrate calc type
	if (psd_calc_tm_define_type(self, "psd_calc_integrate", psd_calc_method_integrate, NULL, 0, 2) == -1) {
		return -1;
	}
	
	// Initialize the integrate over baseline calc type
	if (psd_calc_tm_define_type(self, "psd_calc_integrate_over_baseline", psd_calc_method_integrate_over_baseline, NULL, 1, 2) == -1) {
		return -1;
	}
	
	// Initiailze the check range calc type
	if (param_list_tm_define_type(self->param_tm, "psd_calc_check_range_params", "equals1", PARAM_VALUE_BOOL, "equals2", PARAM_VALUE_BOOL, NULL) == -1) {
		return -1;
	}
	if (psd_calc_tm_define_type(self, "psd_calc_check_range", psd_calc_method_check_range, "psd_calc_check_range_params", 3, 0) == -1) {
		return -1;
	}
	
	
	
	return 0;
}

psd_calc_tm_t *psd_calc_tm_create() {
	
	// Allocate storage for the new manager object
	psd_calc_tm_t *tm = malloc(sizeof(psd_calc_tm_t));
	if (tm == NULL) {
		return NULL;
	}
	
	// Initialize default members
	tm->ref_count = 1;
	
	// Create a psd_calc_type_list_t object for types, if unsuccessful destroy list and return NULL
	if ((tm->types = psd_calc_type_list_create()) == NULL) {
		free(tm);
		return NULL;
	}
	
	// Create a param_list_tm_t object for param_tm, if unsuccesful destroy list and return NULL
	if ((tm->param_tm = param_list_tm_create()) == NULL) {
		psd_calc_tm_dtor(tm);
		return NULL;
	}
	
	// Initialize the filter type definitions
	if (psd_calc_tm_init_calc_types(tm) == -1) {
		psd_calc_tm_dtor(tm);
		return NULL;
	}
	
	return tm;
}

psd_calc_tm_t *psd_calc_tm_incref(psd_calc_tm_t *tm) {
	
	// Check that tm is not NULL
	if (tm == NULL) {
		return NULL;
	}
	
	// Increment the ref_count and return tm
	tm->ref_count++;
	return tm;
}

void psd_calc_tm_decref(psd_calc_tm_t *tm) {
	
	// Check that tm is not NULL
	if (tm == NULL) {
		return;
	}
	
	// Decrement the ref_count and free tm if ref_count == 0
	if (--tm->ref_count == 0) {
		psd_calc_tm_dtor(tm);
	}
}
param_list_tm_t *psd_calc_tm_get_param_tm(const psd_calc_tm_t *tm) {
	
	// Check that tm is not NULL
	if (tm == NULL) {
		return NULL;
	}
	
	return tm->param_tm;
}

int psd_calc_tm_define_type(psd_calc_tm_t *tm, const char *name, psd_calc_method_f method, const char *param_typename, size_t input_num, size_t pos_input_num) {
	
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
	psd_calc_type_t *newtype = psd_calc_type_create(name, method, param_type, input_num, pos_input_num);
	if (newtype == NULL) {
		return -1;
	}
	
	// Generate & add the default operator parameter to the parameter list type object
	if (param_list_type_add_kvp(param_type, "Operator", PARAM_VALUE_STRING, NULL) == -1) {
		psd_calc_type_decref(newtype);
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
		psd_calc_type_decref(newtype);
		return -1;
	}
	
	// Generate & add the default position parameters to the parameter list type object
	for (size_t i = 0; i < pos_input_num; i++) {
		
		// Create a key string for the name of the corresponding position
		char *position_key;
		if (asprintf(&position_key, "%s%zu", "Position", i + 1) == -1) {
			result = -1;
			break;
		}
		
		// Add a new entry to the parameter type definition
		if (param_list_type_add_kvp(param_type, position_key, PARAM_VALUE_STRING, NULL) == -1) {
			free(position_key);
			result = -1;
			break;
		} else {
			free(position_key);
		}
		
	}
	
	// Check if any errors occured
	if (result == -1) {
		psd_calc_type_decref(newtype);
		return -1;
	}
	
	// Add the new type to tm
	if (psd_calc_type_list_ins_next(tm->types, psd_calc_type_list_last(tm->types), newtype) == -1) {
		psd_calc_type_decref(newtype);
		return -1;
	}
	
	return 0;
}

psd_calc_type_t *psd_calc_tm_search(psd_calc_tm_t *tm, const char *name) {
	
	// Check that tm & name are not NULL
	if (tm == NULL || name == NULL) {
		return NULL;
	}
	
	// Check to see if the type manager is empty
	if (psd_calc_type_list_size(tm->types) == 0) {
		return NULL;
	}
	
	// Step through tm->types and search for a type with the corresponding name
	psd_calc_type_t *search = NULL;
	psd_calc_type_list_p *position = psd_calc_type_list_first(tm->types);
	do {
		psd_calc_type_t *current = psd_calc_type_list_get_type(position);
		
		if (strcmp(current->name, name) == 0) {
			search = current;
			break;
		}
		
	} while ((position = psd_calc_type_list_next(position)));
	
	return search;
}

psd_calc_call_list_t *psd_calc_tm_build_call_list(psd_calc_tm_t *tm, param_list_t *procedure, param_list_t *value_inputs, param_list_t *pos_inputs) {
	
	// Check that tm, procedure, & pos_inputs are not NULL
	if (tm == NULL || procedure == NULL || pos_inputs == NULL) {
		return NULL;
	}
	
	// Check that procedure & pos_inputs are not zero in size
	if (param_list_size(procedure) == 0 || param_list_size(pos_inputs) == 0) {
		return NULL;
	}
	
	// Allocate storage for the new call list
	psd_calc_call_list_t *calclist = psd_calc_call_list_create();
	if (calclist == NULL) {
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
		
		// Get the name of the calculation
		char *name = param_list_get_string(sublist, "Operator");
		if (name == NULL) {
			result = -1;
			break;
		}
		
		// Retrieve the calculation type definition from the type manager
		psd_calc_type_t *type = psd_calc_tm_search(tm, name);
		if (type == NULL) {
			result = -1;
			break;
		}
		
		// Validate & correct the sublist using the param_type information
		if (psd_param_list_type_validate_param_list_custom(type->param_type, sublist) != 0) {
			result = -1;
			break;
		}
		
		// Create a new calculation call object
		psd_calc_call_t *call = psd_calc_call_create(type, sublist);
		if (call == NULL) {
			result = -1;
			break;
		}
		
		// If the sublist contains an output reference name, add the string to the call object & to the call list's output_keys
		char *output_refname;
		if ((output_refname = param_list_get_string(sublist, "Output")) != NULL) {
			if(asprintf(&call->output_refname, "%s", output_refname) == -1 || param_list_type_add_kvp(calclist->output_keys, output_refname, PARAM_VALUE_POINTER, NULL)) {
				psd_calc_call_decref(call);
				result = -1;
				break;
			}
			
		}
		
		// Connect the calculation call input & position pointers
		if (strcmp(name, "valueinput") == 0) {
			// Handle the special case when the calculation is valueinput
			
			// Retrieve the lookup string from the value stored in the sublist
			char *lookup = param_list_get_string(sublist, "Input1");
			if (lookup == NULL) {
				psd_calc_call_decref(call);
				result = -1;
				break;
			}
			
			// Retrieve the value stored in value_inputs under the key contained in lookup and set it to the call's result
			double value_input = param_list_get_real(value_inputs, lookup);
			if (isnan(value_input)) {
				psd_calc_call_decref(call);
				result = -1;
				break;
			}
			call->result = value_input;
			
		} else {
			// Handle the normal case for all other calculations
			
			// Connect the inputs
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
				free(lookup_string);
				if (err == -1) {
					input_result = -1;
					break;
				}
				
				// Retrieve the result from the previous call & link it to the current input
				psd_calc_call_t *prev_call = psd_calc_call_list_get_call_for_index(calclist, prev_call_index);
				if (prev_call == NULL) {
					input_result = -1;
					break;
				}
				*(call->inputs + i) = &prev_call->result;
			}
			
			// Check if any errors occured within the for loop
			if (input_result == -1) {
				psd_calc_call_decref(call);
				result = -1;
				break;
			}
			
			// Connect the positions
			int pos_input_result = 0;
			for (size_t i = 0; i < type->pos_input_num; i++) {
				
				// Get the lookup string for the entry in pos_inputs that needs to be linked to the current position pointer
				char *lookup_key;
				if (asprintf(&lookup_key, "Position%zu", i + 1) == -1) {
					pos_input_result = -1;
					break;
				}
				char *lookup = param_list_get_string(sublist, lookup_key);
				free(lookup_key);
				if (lookup == NULL) {
					pos_input_result = -1;
					break;
				}
				
				// Retrieve the pointer value stored in pos_inputs under the key contained in lookup and link it to the current position pointer
				int err;
				point_list_p *pos_input = (point_list_p *) param_list_get_pointer(pos_inputs, lookup, &err);
				if (err == -1) {
					pos_input_result = -1;
					break;
				}
				*(call->positions + i) = pos_input;
				
			}
			
			// Check if any errors occured within the for loop
			if (pos_input_result == -1) {
				psd_calc_call_decref(call);
				result = -1;
				break;
			}
			
		}
		
		// Add the call to the call list
		if (psd_calc_call_list_ins_next(calclist, psd_calc_call_list_last(calclist), call) == -1) {
			psd_calc_call_decref(call);
			result = -1;
			break;
		}

		// Increment the index
		index++;
		
	}  while ((position = param_list_next(position)));
	
	// Check to see if any error occured
	if (result == -1) {
		psd_calc_call_list_decref(calclist);
		return NULL;
	}
	
	return calclist;
}










