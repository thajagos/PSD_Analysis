#ifndef PSD_ANALYSIS_H
#define PSD_ANALYSIS_H

#include <stdbool.h>

#include "csv_file.h"
#include "data_real.h"

struct psd_datarange_t {
	double xor;
	double xinc;
	double yor;
	double yinc;
	bool ext_range;
	long int wpos;
};

point_t *csv_line_to_point(const csv_file_line_t *line);

point_list_t *csv_file_to_point_list(const csv_file_t *csv_file);

csv_file_t *point_list_to_csv(const point_list_t *list);

point_list_t *load_csv_to_point_list(const char *path, const char *delimiter);

point_list_t *load_badpulse_csv_to_point_list(const char *path, const char *delimiter);

point_list_t *read_hex_to_point_list(FILE* hexdata, struct psd_datarange_t range);

#endif