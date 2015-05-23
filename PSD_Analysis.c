#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "PSD_Analysis.h"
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






