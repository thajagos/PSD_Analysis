#ifndef spectra_h
#define spectra_h

#include <gsl/gsl_interp.h>

#include "data_real.h"

double spectrum_integrate_simple(const point_list_t *data);

double spectrum_integrate_trapezoidal(const point_list_t *data);

point_list_t *spectrum_normalize_height(point_list_t *data);

point_list_t *spectrum_normalize_height_new(const point_list_t *data);

point_list_t *spectrum_rescale_height(point_list_t *data, double new_min, double new_max);

point_list_t *spectrum_rescale_height_new(const point_list_t *data, double new_min, double new_max);

point_list_t *spectrum_normalize_area(point_list_t *data);

point_list_t *spectrum_normalize_area_new(const point_list_t *data);

point_list_t *spectrum_pad_singlevalue(point_list_t *data1, const point_list_t *data2, double value);

point_list_t *spectrum_pad_singlevalue_new(const point_list_t *data1, const point_list_t *data2, double value);

point_list_t *spectrum_interpolate(point_list_t *data1, const point_list_t *data2, const gsl_interp_type *interp_type, double def_val);

point_list_t *spectrum_interpolate_new(const point_list_t *data1, const point_list_t *data2, const gsl_interp_type *interp_type, double def_val);

point_list_t *spectrum_merge_points(point_list_t *data1, const point_list_t *data2, const gsl_interp_type *interp_type, double def_val);

point_list_t *spectrum_merge_points_new(const point_list_t *data1, const point_list_t *data2, const gsl_interp_type *interp_type, double def_val);

int spectra_compare_x_points(point_list_t *data1, point_list_t *data2);

#endif
