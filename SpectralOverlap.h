#ifndef SpectralOverlap_h
#define SpectralOverlap_h

#define _GNU_SOURCE

#include <stdio.h>
#include <gsl/gsl_histogram.h>

#include "csv_file.h"
#include "data_abstract.h"
#include "data_real.h"
#include "spectra.h"

point_t *csv_line_to_point(csv_file_line_t *line);

point_list_t *csv_file_to_point_list(const csv_file_t *csv_file);

csv_file_t *point_list_to_csv(point_list_t *list);

point_list_t *load_csv_to_point_list(char *path, char *delimiter);

#endif