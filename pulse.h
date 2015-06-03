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

point_list_p *pulse_get_point_for_xval(const point_list_t *list, double xval);


/***** Pulse Filter Function Declarations *****/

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


/***** Pulse Trigger Function Declarations *****/

point_list_p *pulse_trigger_leading_edge(point_list_p *position, double threshold);

point_list_p *pulse_trigger_falling_edge(point_list_p *position, double threshold);

point_list_p *pulse_trigger_zero_crossing(point_list_p *position);

point_list_p *pulse_trigger_continue_n_points(point_list_p *position, size_t n);


/***** Pulse Calculation Function Declarations *****/

double pulse_calc_average(point_list_p *position, point_list_p *end);

double pulse_calc_integrate(point_list_p *position, point_list_p *end);

double pulse_calc_integrate_over_baseline(point_list_p *position, point_list_p *end, double baseline);

double pulse_calc_find_ymax(point_list_p *position, point_list_p *end);

double pulse_calc_find_ymin(point_list_p *position, point_list_p *end);





/***** Trigger Object & Function Declarations *****/

typedef struct pulse_trig_t pulse_trig_t;


pulse_trig_t *pulse_trig_create();

pulse_trig_t *pulse_trig_incref(pulse_trig_t *trigger);

void pulse_trig_decref(pulse_trig_t *trigger);

point_list_t *pulse_trig_get_pulse(pulse_trig_t *trigger);

point_list_p *pulse_trig_get_edge(pulse_trig_t *trigger);

point_list_p *pulse_trig_get_max(pulse_trig_t *trigger);

double pulse_trig_get_threshold(pulse_trig_t *trigger);

double pulse_trig_get_baseline(pulse_trig_t *trigger);

int pulse_trig_leading_edge(point_list_t *data, pulse_trig_t **trig_p, double threshold);


/***** Peak Object & Function Declarations *****/

typedef struct pulse_peak_t pulse_peak_t;


pulse_peak_t *pulse_peak_create(point_list_p *takeoff, point_list_p *apex, point_list_p *touchdown);

pulse_peak_t *pulse_peak_incref(pulse_peak_t *peak);

void pulse_peak_decref(pulse_peak_t *peak);

point_list_p *pulse_peak_get_takeoff(pulse_peak_t *peak);

point_list_p *pulse_peak_get_apex(pulse_peak_t *peak);

point_list_p *pulse_peak_get_touchdown(pulse_peak_t *peak);

pulse_peak_t *pulse_peak_copy(const pulse_peak_t *peak);


/***** Peak List Object & Function Declarations *****/

typedef struct pulse_peak_list_t pulse_peak_list_t;

typedef struct pulse_peak_list_p pulse_peak_list_p;


pulse_peak_list_t *pulse_peak_list_create();

pulse_peak_list_t *pulse_peak_list_incref(pulse_peak_list_t *list);

void pulse_peak_list_decref(pulse_peak_list_t *list);

size_t pulse_peak_list_size(const pulse_peak_list_t *list);

pulse_peak_list_p *pulse_peak_list_first(const pulse_peak_list_t *list);

pulse_peak_list_p *pulse_peak_list_next(const pulse_peak_list_p *position);

pulse_peak_list_p *pulse_peak_list_last(const pulse_peak_list_t *list);

int pulse_peak_list_ins_next(pulse_peak_list_t *list, pulse_peak_list_p *position, pulse_peak_t *peak);

int pulse_peak_list_rem_next(pulse_peak_list_t *list, pulse_peak_list_p *position, pulse_peak_t **peak);

int pulse_peak_list_del_next(pulse_peak_list_t *list, pulse_peak_list_p *position);

pulse_peak_t *pulse_peak_list_get_peak(const pulse_peak_list_p *position);

pulse_peak_list_t *pulse_peak_list_copy(const pulse_peak_list_t *list);


/***** Peak Finding Function Declarations *****/

point_list_p *pulse_find_peak_simple(const point_list_t *data, point_list_p *start, double threshold);

pulse_peak_t *pulse_trig_find_peak_simple(const pulse_trig_t *trigger);

pulse_peak_list_t *pulse_trig_find_peak_multiple(const pulse_trig_t *trigger, double second_thresh);

pulse_peak_list_t *pulse_find_peaks_hplctrad(const point_list_t *data, double takeoff_thresh, double touchdown_thresh, size_t bunchsize, size_t intervals);



#endif
