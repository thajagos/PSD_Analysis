#ifndef PULSE_H
#define PULSE_H

#include <math.h>
#include <stdarg.h>
#include <stddef.h>

#include "data_real.h"


/***** Basic Utility Function Declarations *****/

int pulse_find_time_zero(const point_list_t *data, point_list_p **data_pos, size_t *index);

double pulse_find_time_stepsize(const point_list_t *data, point_list_p *t_zero_p);

point_list_t *pulse_fix_bad_time_axis(point_list_t *data, double stepsize, size_t zero_offset);

point_list_t *pulse_fix_bad_time_axis_new(const point_list_t *data, double stepsize, size_t zero_offset);

point_list_t *pulse_moving_window_average(point_list_t *data, size_t wsize);

point_list_t *pulse_moving_window_average_new(const point_list_t *data, size_t wsize);

point_list_t *pulse_add(point_list_t *data1, const point_list_t *data2);

point_list_t *pulse_add_new(const point_list_t *data1, const point_list_t *data2);

point_list_t *pulse_subtract(point_list_t *data1, const point_list_t *data2);

point_list_t *pulse_subtract_new(const point_list_t *data1, const point_list_t *data2);

point_list_t *pulse_multiply(point_list_t *data1, const point_list_t *data2);

point_list_t *pulse_multiply_new(const point_list_t *data1, const point_list_t *data2);

point_list_t *pulse_divide(point_list_t *data1, const point_list_t *data2);

point_list_t *pulse_divide_new(const point_list_t *data1, const point_list_t *data2);

point_list_t *pulse_add_value(point_list_t *data, double value);

point_list_t *pulse_add_value_new(const point_list_t *data, double value);

point_list_t *pulse_multiply_value(point_list_t *data, double value);

point_list_t *pulse_multiply_value_new(const point_list_t *data, double value);

point_list_t *pulse_differentiate(point_list_t *data);

point_list_t *pulse_differentiate_new(const point_list_t *data);

point_list_t *pulse_integrate(point_list_t *data);

point_list_t *pulse_integrate_new(const point_list_t *data);

point_list_t *pulse_generate_function(double xstart, double stepsize, size_t n, size_t argc, double (*func)(double xval, size_t argc, va_list ap), ...);

point_list_t *pulse_generate_function_for_existing(const point_list_t *data, size_t argc, double (*func)(double xval, size_t argc, va_list ap), ...);


/***** Trigger Object & Function Declarations *****/

typedef struct pulse_trig_t {
	point_list_t * const pulse;
	point_list_p * const edge;
	point_list_p * const max;
	const double threshold;
	const double baseline;
} pulse_trig_t;

pulse_trig_t *pulse_trig_create();

pulse_trig_t *pulse_trig_incref(pulse_trig_t *trigger);

void pulse_trig_decref(pulse_trig_t *trigger);

int pulse_trig_leading_edge(point_list_t *data, pulse_trig_t **trig_p, double threshold);


/***** Peak Finding Function Declarations *****/

point_list_p *pulse_find_peak_simple(const point_list_t *data, point_list_p *start, double threshold);

point_list_p *pulse_trig_find_peak_simple(const pulse_trig_t *trigger);

point_list_t *pulse_trig_find_peak_multiple(const pulse_trig_t *trigger, double second_thresh);

#endif
