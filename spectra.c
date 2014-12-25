#include <assert.h>
#include <gsl/gsl_spline.h>
#include <gsl/gsl_statistics_double.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "spectra.h"


double spectrum_integrate_simple(const point_list_t *data) {
    // Check that NULL was not passed for data
    if (data == NULL) {
        return NAN;
    }
    
    // Check that the data is x-sorted in ascending order, and that every x-value is unique, return NAN if either is not true
    if (point_list_get_x_sorted(data) != 1 || point_list_get_x_unique(data) != true) {
        return NAN;
    }
    
    // Find size of the data, return NAN if it is zero
    if (point_list_size(data) == 0) {
        return NAN;
    }
    
    // Step through the list and sum all the y-values for each point
    point_list_p *position = point_list_first(data);
    double sum = 0;
    
    do {
        point_t *point = point_list_get_point(position);
        
        sum += point_get_y(point);
        
    } while ((position = point_list_next(position)));
    
    return sum;
}

double spectrum_integrate_trapezoidal(const point_list_t *data) {
    // Check that NULL was not passed for data
    if (data == NULL) {
        return NAN;
    }
    
    // Check that the data is x-sorted in ascending order, and that every x-value is unique, return NAN if either is not true
    if (point_list_get_x_sorted(data) != 1 || point_list_get_x_unique(data) != true) {
        return NAN;
    }
    
    // Check that the size of the data is less than 2, return NAN if not
    if (point_list_size(data) < 2) {
        return NAN;
    }
    
    // Get the value of the first point in the list and set up the trapezoid calculation
    point_list_p *position = point_list_first(data);
    point_t *point = point_list_get_point(position);
    double prev_x = point_get_x(point);
    double prev_y = point_get_y(point);
    double curr_x, curr_y;
    double sum = 0.0;
    
    // Step through the list and calculate the area of each trapezoid
    while ((position = point_list_next(position))) {
        point = point_list_get_point(position);
        curr_x = point_get_x(point);
        curr_y = point_get_y(point);
        
        sum += (curr_x - prev_x) * ((prev_y + curr_y) / 2);
    }
    
    return sum;
}

point_list_t *spectrum_normalize_height(point_list_t *data) {
    // Check that NULL was not passed for data
    if (data == NULL) {
        return NULL;
    }
    
    // Check that that every x-value is unique, return NAN if not
    if (point_list_get_x_unique(data) != true) {
        return NULL;
    }
    
    // Find size of the data, return NULL if it is zero
    size_t data_size = point_list_size(data);
    if (data_size == 0) {
        return NULL;
    }
    
    // Convert point list y-values to a double array
    double *y_values = point_list_y_array(data);
    if (y_values == NULL) {
        return NULL;
    }
    
    // Find min and max values in the passed data
    double max = gsl_stats_max(y_values, 1, data_size);
    double min = gsl_stats_min(y_values, 1, data_size);
    
    // Cleanup so far
    free(y_values);
    
    // Step through the list and recalculate the y-value for each point
    point_list_p *position = point_list_first(data);
    
    do {
        point_t *point = point_list_get_point(position);
        
        double newvalue = (point_get_y(point) - min) / (max - min);
        
        point_set_y(point, newvalue);
        
    } while ((position = point_list_next(position)));
    
    return data;
}

point_list_t *spectrum_normalize_height_new(const point_list_t *data) {
    // Check that NULL was not passed for data
    if (data == NULL) {
        return NULL;
    }
    
    // Check that that every x-value is unique, return NAN if not
    if (point_list_get_x_unique(data) != true) {
        return NULL;
    }
    
    // Find size of the data, return NULL if it is zero
    size_t data_size = point_list_size(data);
    if (data_size == 0) {
        return NULL;
    }
    
    // Convert point list y-values to a double array
    double *y_values = point_list_y_array(data);
    if (y_values == NULL) {
        return NULL;
    }
    
    // Find min and max values in the passed data
    double max = gsl_stats_max(y_values, 1, data_size);
    double min = gsl_stats_min(y_values, 1, data_size);
    
    // Cleanup so far
    free(y_values);
    
    // Copy the input data to a new point list
    point_list_t *normalized = point_list_copy(data);
    if (normalized == NULL) {
        return NULL;
    }
    
    // Step through the copied list and recalculate the y-value for each point
    point_list_p *position = point_list_first(normalized);
    
    do {
        point_t *point = point_list_get_point(position);
        
        double newvalue = (point_get_y(point) - min) / (max - min);
        
        point_set_y(point, newvalue);
        
    } while ((position = point_list_next(position)));
    
    return normalized;
}

point_list_t *spectrum_rescale_height(point_list_t *data, double new_min, double new_max) {
    // Check that NULL was not passed for data
    if (data == NULL) {
        return NULL;
    }
    
    // Check that that every x-value is unique, return NAN if not
    if (point_list_get_x_unique(data) != true) {
        return NULL;
    }
    
    // Find size of the data, return NULL if it is zero
    size_t data_size = point_list_size(data);
    if (data_size == 0) {
        return NULL;
    }
    
    // Convert point list y-values to a double array
    double *y_values = point_list_y_array(data);
    if (y_values == NULL) {
        return NULL;
    }
    
    // Find min and max values in the passed data
    double max = gsl_stats_max(y_values, 1, data_size);
    double min = gsl_stats_min(y_values, 1, data_size);
    
    // Cleanup so far
    free(y_values);
    
    // Step through the list and recalculate the y-value for each point
    point_list_p *position = point_list_first(data);
    
    do {
        point_t *point = point_list_get_point(position);
        
        double newvalue = (point_get_y(point) - min) / (max - min);
        newvalue = newvalue * (new_max - new_min) + new_min;
        
        point_set_y(point, newvalue);
        
    } while ((position = point_list_next(position)));
    
    return data;
}

point_list_t *spectrum_rescale_height_new(const point_list_t *data, double new_min, double new_max) {
    // Check that NULL was not passed for data
    if (data == NULL) {
        return NULL;
    }
    
    // Check that that every x-value is unique, return NAN if not
    if (point_list_get_x_unique(data) != true) {
        return NULL;
    }
    
    // Find size of the data, return NULL if it is zero
    size_t data_size = point_list_size(data);
    if (data_size == 0) {
        return NULL;
    }
    
    // Convert point list y-values to a double array
    double *y_values = point_list_y_array(data);
    if (y_values == NULL) {
        return NULL;
    }
    
    // Find min and max values in the passed data
    double max = gsl_stats_max(y_values, 1, data_size);
    double min = gsl_stats_min(y_values, 1, data_size);
    
    // Cleanup so far
    free(y_values);
    
    // Copy the input data to a new point list
    point_list_t *rescaled = point_list_copy(data);
    if (rescaled == NULL) {
        return NULL;
    }
    
    // Step through the copied list and recalculate the y-value for each point
    point_list_p *position = point_list_first(rescaled);
    
    do {
        point_t *point = point_list_get_point(position);
        
        double newvalue = (point_get_y(point) - min) / (max - min);
        newvalue = newvalue * (new_max - new_min) + new_min;
        
        point_set_y(point, newvalue);
        
    } while ((position = point_list_next(position)));
    
    return rescaled;
}

point_list_t *spectrum_normalize_area(point_list_t *data) {
    // Check that NULL was not passed for data
    if (data == NULL) {
        return NULL;
    }
    
    // Check that the data is x-sorted in ascending order, and that every x-value is unique, return NULL if either is not true
    if (point_list_get_x_sorted(data) != 1 || point_list_get_x_unique(data) != true) {
        return NULL;
    }
    
    // Find size of the data, return NULL if it is zero
    size_t data_size = point_list_size(data);
    if (data_size == 0) {
        return NULL;
    }
    
    // Find total area of the spectrum
    double area = spectrum_integrate_trapezoidal(data);
    if (area == NAN) {
        return NULL;
    }
    
    // Step through the list and recalculate the y-value for each point
    point_list_p *position = point_list_first(data);
    
    do {
        point_t *point = point_list_get_point(position);
        
        double newvalue = (1.0 / area) * point_get_y(point);
        
        point_set_y(point, newvalue);
        
    } while ((position = point_list_next(position)));
    
    return data;
}

point_list_t *spectrum_normalize_area_new(const point_list_t *data) {
    // Check that NULL was not passed for data
    if (data == NULL) {
        return NULL;
    }
    
    // Check that the data is x-sorted in ascending order, and that every x-value is unique, return NULL if either is not true
    if (point_list_get_x_sorted(data) != 1 || point_list_get_x_unique(data) != true) {
        return NULL;
    }
    
    // Find size of the data, return NULL if it is zero
    size_t data_size = point_list_size(data);
    if (data_size == 0) {
        return NULL;
    }
    
    // Find total area of the spectrum
    double area = spectrum_integrate_trapezoidal(data);
    if (area == NAN) {
        return NULL;
    }
    
    // Copy the input data to a new point list
    point_list_t *normalized = point_list_copy(data);
    if (normalized == NULL) {
        return NULL;
    }
    
    // Step through the copied list and recalculate the y-value for each point
    point_list_p *position = point_list_first(normalized);
    
    do {
        point_t *point = point_list_get_point(position);
        
        double newvalue = (1.0 / area) * point_get_y(point);
        
        point_set_y(point, newvalue);
        
    } while ((position = point_list_next(position)));
    
    return normalized;
}

point_list_t *spectrum_pad_singlevalue(point_list_t *data1, const point_list_t *data2, double value) {
    // Check that NULL was not passed for data1 or data2
    if (data1 == NULL || data2 == NULL) {
        return NULL;
    }
    
    // Check that data1 and data2 are x-sorted in ascending order
    if (point_list_get_x_sorted(data1) != 1  || point_list_get_x_sorted(data2) != 1) {
        return NULL;
    }
    
    // Check that every x-value in data1 & data2 are unique within their respective point lists, return NULL if not
    if (point_list_get_x_unique(data1) != true || point_list_get_x_unique(data2) != true) {
        return NULL;
    }
    
    // Check that the size of data1 & data2 is not zero
    if (point_list_size(data1) == 0 || point_list_size(data2) == 0) {
        return NULL;
    }
    
    // Get position pointers for data1 & data2
    point_list_p *position1 = point_list_first(data1);
    point_list_p *position2 = point_list_first(data2);
    
    // Find min and max x-values from data1 to determine its range
    double data1_xmin = point_get_x(point_list_get_point(position1));
    double data1_xmax = point_get_x(point_list_get_point(point_list_last(data1)));
    
    // Step through data2, check if any points are outside the range of data1; if so, add a corresponding point to the end of data1, with a y-value of the passed value variable
    do {
        point_t *point2 = point_list_get_point(position2);
        
        if (point_get_x(point2) < data1_xmin || point_get_x(point2) > data1_xmax) {
            point_t *newpoint = point_create(point_get_x(point2), value);
            point_list_ins_next(data1, point_list_last(data1), newpoint);
        }
        
    } while ((position2 = point_list_next(position2)));
    
    /*********************************************************
     ********** THIS NEED TO BE CHANGED EVENTUALLY ***********
     *********************************************************/
    
    // Check that all x-values in data1 are unique and reset x_unique flag
    assert(point_list_verify_x_unique(data1));
    
    // Sort padded by x-values
    point_list_sort_x_ascending(data1);
    
    return data1;
}

point_list_t *spectrum_pad_singlevalue_new(const point_list_t *data1, const point_list_t *data2, double value) {
    // Check that NULL was not passed for data1 or data2
    if (data1 == NULL || data2 == NULL) {
        return NULL;
    }
    
    // Check that data1 and data2 are x-sorted in ascending order
    if (point_list_get_x_sorted(data1) != 1  || point_list_get_x_sorted(data2) != 1) {
        return NULL;
    }
    
    // Check that every x-value in data1 & data2 are unique within their respective point lists, return NULL if not
    if (point_list_get_x_unique(data1) != true || point_list_get_x_unique(data2) != true) {
        return NULL;
    }
    
    // Check that size of data1 & data2 is not zero
    if (point_list_size(data1) == 0 || point_list_size(data2) == 0) {
        return NULL;
    }
    
    // Create a copy of data1 to hold the new data
    point_list_t *padded = point_list_copy(data1);
    if (padded == NULL) {
        return NULL;
    }
    
    // Get position pointers for data1 & data2
    point_list_p *position1 = point_list_first(data1);
    point_list_p *position2 = point_list_first(data2);
    
    // Find min and max x-values from data1 to determine its range
    double data1_xmin = point_get_x(point_list_get_point(position1));
    double data1_xmax = point_get_x(point_list_get_point(point_list_last(data1)));
    
    // Step through data2, check if any points are outside the range of data1; if so, add a corresponding point to the end of padded, with a y-value of the passed value variable
    do {
        point_t *point2 = point_list_get_point(position2);
        
        if (point_get_x(point2) < data1_xmin || point_get_x(point2) > data1_xmax) {
            point_t *newpoint = point_create(point_get_x(point2), value);
            point_list_ins_next(padded, point_list_last(padded), newpoint);
        }
        
    } while ((position2 = point_list_next(position2)));
    
    /*********************************************************
     ********** THIS NEED TO BE CHANGED EVENTUALLY ***********
     *********************************************************/
    
    // Check that all x-values in data1 are unique and reset x_unique flag
    assert(point_list_verify_x_unique(padded));
    
    // Sort padded by x-values
    point_list_sort_x_ascending(padded);
    
    return padded;
}

point_list_t *spectrum_interpolate(point_list_t *data1, const point_list_t *data2, const gsl_interp_type *interp_type, double def_val) {
    // Check that NULL was not passed for data1, data2, or interp_type
    if (data1 == NULL || data2 == NULL || interp_type == NULL) {
        return NULL;
    }
    
    // Check that data1 and data2 are x-sorted in ascending order
    if (point_list_get_x_sorted(data1) != 1  || point_list_get_x_sorted(data2) != 1) {
        return NULL;
    }
    
    // Check that every x-value in data1 & data2 are unique within their respective point lists, return NULL if not
    if (point_list_get_x_unique(data1) != true || point_list_get_x_unique(data2) != true) {
        return NULL;
    }
    
    // Find size of data1 & data2, return NULL if either are zero
    size_t data1_size = point_list_size(data1);
    size_t data2_size = point_list_size(data2);
    if (data1_size == 0 || data2_size == 0) {
        return NULL;
    }
    
    // Retrieve arrays for the x- & y-values of data1
    double *data1_xvalues = point_list_x_array(data1);
    double *data1_yvalues = point_list_y_array(data1);
    if (data1_xvalues == NULL || data1_yvalues == NULL) {
        free(data1_xvalues);
        free(data1_yvalues);
        return NULL;
    }
    
    // Allocate and initialize the interpolation spline & accelaration objects
    gsl_interp_accel *acc = gsl_interp_accel_alloc();
    gsl_spline *spline = gsl_spline_alloc(interp_type, data1_size);
    gsl_spline_init(spline, data1_xvalues, data1_yvalues, data1_size);
    
    // Find the min & max values of data1
    double data1_xmin = point_get_x(point_list_get_point(point_list_first(data1)));
    double data1_xmax = point_get_x(point_list_get_point(point_list_last(data1)));
    
    // Step through data2 and for each value, check if a corresponding value exists in data1; if not, interpolate the y-value and insert it into data1
    point_list_p *data1_pos = point_list_first(data1);
    point_list_p *data2_pos = point_list_first(data2);
    
    point_list_p *data1_ins = NULL;
    
    do {
        
        // Get the x-values of the current data points
        double data1_xval = point_get_x(point_list_get_point(data1_pos));
        double data2_xval = point_get_x(point_list_get_point(data2_pos));
        
        // Step through data1 until the current point has an x-value >= the data2 x-value; delete all data1 points that dont have a correspoinding data2 point
        while (data1_xval < data2_xval) {
            point_list_del_next(data1, data1_ins);
            
            // Increment data1_pos
            if (data1_ins == NULL) {
                data1_pos = point_list_first(data1);
            } else {
                data1_pos = point_list_next(data1_pos);
            }
            
            // Check if data1_pos is NULL (end of list), if so, use a goto to break out of the nested loop to the finish label
            if (data1_pos == NULL) {
                goto finish;
            }
            
            // Get the next data1 value
            data1_xval = point_get_x(point_list_get_point(data1_pos));
            
        }
        
        // Unless data1_xval == data2_xval, a new point needs to be added to data1 at the x-value of data2_xval; if data2_xval is within the range of data1m the new point is interpolated from the orginal data1 values, otherwise the default y-value is used. Once generated, the new point is then inserted after data1_ins
        if (data1_xval != data2_xval) {
            point_t *newpoint;
            
            if (data2_xval >= data1_xmin && data2_xval <= data1_xmax) {
                // data2_xval is within the range of data1
                newpoint = point_create(data2_xval, gsl_spline_eval(spline, data2_xval, acc));
            } else {
                // data2_xval is outside the range of data1
                newpoint = point_create(data2_xval, def_val);
            }
            
            // Insert the new point at the insertion position
            point_list_ins_next(data1, data1_ins, newpoint);
            
            // If data1_ins is NULL, the insertion was at the head of the list and incrementing data1_ins needs special handeling; otherwise in this case the insertion position is incremented from the previous insertion point
            if (data1_ins == NULL) {
                data1_ins = point_list_first(data1);
            } else {
                data1_ins = point_list_next(data1_ins);
            }
        } else {
            data1_ins = data1_pos;
        }
        
    } while ((data2_pos = point_list_next(data2_pos)));
    
    // Delete any remaining points in data1
    while (point_list_next(data1_pos) != NULL) {
        point_list_del_next(data1, data1_pos);
    }
    
finish:
    while (data2_pos != NULL) {
        // Assign the default y-value to every remaining point in data2 and insert the points at the end of data1
        point_t *newpoint = point_create(point_get_x(point_list_get_point(data2_pos)), def_val);
        point_list_ins_next(data1, point_list_last(data1), newpoint);
        data2_pos = point_list_next(data2_pos);
    }
    
    /*********************************************************
     ********** THESE NEED TO BE CHANGED EVENTUALLY **********
     *********************************************************/
    
    // Check that all x-values in data1 are sorted & unique and reset flags
    assert(point_list_verify_x_ascending(data1));
    assert(point_list_verify_x_unique(data1));
    
    // Cleanup
    free(data1_xvalues);
    free(data1_yvalues);
    gsl_spline_free(spline);
    gsl_interp_accel_free(acc);
    
    return data1;
}

point_list_t *spectrum_interpolate_new(const point_list_t *data1, const point_list_t *data2, const gsl_interp_type *interp_type, double def_val) {
    // Check that NULL was not passed for data1, data2, or interp_type
    if (data1 == NULL || data2 == NULL || interp_type == NULL) {
        return NULL;
    }
    
    // Check that data1 and data2 are x-sorted in ascending order
    if (point_list_get_x_sorted(data1) != 1  || point_list_get_x_sorted(data2) != 1) {
        return NULL;
    }
    
    // Check that every x-value in data1 & data2 are unique within their respective point lists, return NULL if not
    if (point_list_get_x_unique(data1) != true || point_list_get_x_unique(data2) != true) {
        return NULL;
    }
    
    // Find size of data1 & data2, return NULL if either are zero
    size_t data1_size = point_list_size(data1);
    size_t data2_size = point_list_size(data2);
    if (data1_size == 0 || data2_size == 0) {
        return NULL;
    }
    
    // Create a new point list to hold the recalculated values of data1
    point_list_t *interpolated = point_list_create();
    if (interpolated == NULL) {
        return NULL;
    }
    
    // Retrieve arrays for the x- & y-values of data1
    double *data1_xvalues = point_list_x_array(data1);
    double *data1_yvalues = point_list_y_array(data1);
    if (data1_xvalues == NULL || data1_yvalues == NULL) {
        free(data1_xvalues);
        free(data1_yvalues);
        return NULL;
    }
    
    // Allocate and initialize the interpolation spline & accelaration objects
    gsl_interp_accel *acc = gsl_interp_accel_alloc();
    gsl_spline *spline = gsl_spline_alloc(interp_type, data1_size);
    gsl_spline_init(spline, data1_xvalues, data1_yvalues, data1_size);
    
    // Find the min & max values of data1
    double data1_xmin = point_get_x(point_list_get_point(point_list_first(data1)));
    double data1_xmax = point_get_x(point_list_get_point(point_list_last(data1)));
    
    // Step through data2 and for each value, check if a corresponding value exists in data1; if not, interpolate the y-value and insert it into data1
    point_list_p *data1_pos = point_list_first(data1);
    point_list_p *data2_pos = point_list_first(data2);
    
    do {
        
        // Get the x-values of the current data points
        double data1_xval = point_get_x(point_list_get_point(data1_pos));
        double data2_xval = point_get_x(point_list_get_point(data2_pos));
        
        // Step through data1 until the current point has an x-value >= the data2 x-value
        while (data1_xval < data2_xval) {
            
            // Increment data1_pos
            data1_pos = point_list_next(data1_pos);
            
            // Check if data1_pos is NULL (end of list), if so, use a goto to break out of the nested loop to the finish label
            if (data1_pos == NULL) {
                goto finish;
            }
            
            // Get the next data1 value
            data1_xval = point_get_x(point_list_get_point(data1_pos));
            
        }
        
        // Unless data1_xval == data2_xval, a new point needs to be generated at the x-value of data2_xval; if data2_xval is within the range of data1 the new point is interpolated from the orginal data1 values, otherwise the default y-value is used. Once generated, the new point is then inserted at the end of interpolated. If data1_xval == data2_xval, the point is copied and inserted at the end of interpolated
        point_t *newpoint;
        if (data1_xval != data2_xval) {

            if (data2_xval >= data1_xmin && data2_xval <= data1_xmax) {
                // data2_xval is within the range of data1
                newpoint = point_create(data2_xval, gsl_spline_eval(spline, data2_xval, acc));
            } else {
                // data2_xval is outside the range of data1
                newpoint = point_create(data2_xval, def_val);
            }
        } else {
            newpoint = point_copy(point_list_get_point(data1_pos));
        }
        
        // Insert the point at the end of interpolated
        point_list_ins_next(interpolated, point_list_last(interpolated), newpoint);
        
    } while ((data2_pos = point_list_next(data2_pos)));
    
finish:
    while (data2_pos != NULL) {
        // Assign the default y-value to every remaining point in data2 and insert the points at the end of interpolated
        point_t *newpoint = point_create(point_get_x(point_list_get_point(data2_pos)), def_val);
        point_list_ins_next(interpolated, point_list_last(interpolated), newpoint);
        data2_pos = point_list_next(data2_pos);
    }
    
    /*********************************************************
     ********** THESE NEED TO BE CHANGED EVENTUALLY **********
     *********************************************************/
    
    // Check that all x-values in interpolated are sorted & unique and reset flags
    assert(point_list_verify_x_ascending(interpolated));
    assert(point_list_verify_x_unique(interpolated));
    
    // Cleanup
    free(data1_xvalues);
    free(data1_yvalues);
    gsl_spline_free(spline);
    gsl_interp_accel_free(acc);
    
    return interpolated;
}

point_list_t *spectrum_merge_points(point_list_t *data1, const point_list_t *data2, const gsl_interp_type *interp_type, double def_val) {
    // Check that NULL was not passed for data1, data2, or interp_type
    if (data1 == NULL || data2 == NULL || interp_type == NULL) {
        return NULL;
    }
    
    // Check that data1 and data2 are x-sorted in ascending order
    if (point_list_get_x_sorted(data1) != 1  || point_list_get_x_sorted(data2) != 1) {
        return NULL;
    }
    
    // Check that every x-value in data1 & data2 are unique within their respective point lists, return NULL if not
    if (point_list_get_x_unique(data1) != true || point_list_get_x_unique(data2) != true) {
        return NULL;
    }
    
    // Find size of data1 & data2, return NULL if either are zero
    size_t data1_size = point_list_size(data1);
    size_t data2_size = point_list_size(data2);
    if (data1_size == 0 || data2_size == 0) {
        return NULL;
    }
    
    // Retrieve arrays for the x- & y-values of data1
    double *data1_xvalues = point_list_x_array(data1);
    double *data1_yvalues = point_list_y_array(data1);
    if (data1_xvalues == NULL || data1_yvalues == NULL) {
        free(data1_xvalues);
        free(data1_yvalues);
        return NULL;
    }
    
    // Allocate and initialize the interpolation spline & accelaration objects
    gsl_interp_accel *acc = gsl_interp_accel_alloc();
    gsl_spline *spline = gsl_spline_alloc(interp_type, data1_size);
    gsl_spline_init(spline, data1_xvalues, data1_yvalues, data1_size);
    
    // Find the min & max values of data1
    double data1_xmin = point_get_x(point_list_get_point(point_list_first(data1)));
    double data1_xmax = point_get_x(point_list_get_point(point_list_last(data1)));
    
    // Step through data2 and for each value, check if a corresponding value exists in data1; if not, interpolate the y-value and insert it into data1
    point_list_p *data1_pos = point_list_first(data1);
    point_list_p *data2_pos = point_list_first(data2);
    
    point_list_p *data1_ins = NULL;
    
    do {
        
        // Get the x-values of the current data points
        double data1_xval = point_get_x(point_list_get_point(data1_pos));
        double data2_xval = point_get_x(point_list_get_point(data2_pos));
        
        // Step through data1 until the current point has an x-value >= the data2 x-value
        while (data1_xval < data2_xval) {
            data1_ins = data1_pos;
            data1_pos = point_list_next(data1_pos);
            
            // Check if data1_pos is NULL (end of list), if so, use a goto to break out of the nested loop to the finish label
            if (data1_pos == NULL) {
                goto finish;
            }
            
            // Get the next data1 value
            data1_xval = point_get_x(point_list_get_point(data1_pos));
        }
        
        // Unless data1_xval == data2_xval, a new point needs to be added to data1 at the x-value of data2_xval; if data2_xval is within the range of data1, the new point is interpolated from the original data1 values, otherwise the default y-value is used. Once generated, the new point is then inserted after data1_ins
        if (data1_xval != data2_xval) {
            point_t *newpoint;
            
            if (data2_xval >= data1_xmin && data2_xval <= data1_xmax) {
                // data2_xval is within the range of data1
                newpoint = point_create(data2_xval, gsl_spline_eval(spline, data2_xval, acc));
            } else {
                // data2_xval is outside the range of data1
                newpoint = point_create(data2_xval, def_val);
            }
            
            // Insert the new point at the insertion position
            point_list_ins_next(data1, data1_ins, newpoint);
            
            // If data1_ins is NULL, the insertion was at the head of the list and incrementing data1_ins needs special handeling; otherwise in this case the insertion position is incremented from the previous insertion point
            if (data1_ins == NULL) {
                data1_ins = point_list_first(data1);
            } else {
                data1_ins = point_list_next(data1_ins);
            }
        } else {
            data1_ins = data1_pos;
        }
        
    } while ((data2_pos = point_list_next(data2_pos)));
    
finish:
    while (data2_pos != NULL) {
        // Assign the default y-value to every remaining point in data2 and insert the points at the end of data1
        point_t *newpoint = point_create(point_get_x(point_list_get_point(data2_pos)), def_val);
        point_list_ins_next(data1, point_list_last(data1), newpoint);
        data2_pos = point_list_next(data2_pos);
    }
    
    /*********************************************************
     ********** THESE NEED TO BE CHANGED EVENTUALLY **********
     *********************************************************/
    
    // Check that all x-values in data1 are sorted & unique and reset flags
    assert(point_list_verify_x_ascending(data1));
    assert(point_list_verify_x_unique(data1));
    
    // Cleanup
    free(data1_xvalues);
    free(data1_yvalues);
    gsl_spline_free(spline);
    gsl_interp_accel_free(acc);
    
    return data1;
}

point_list_t *spectrum_merge_points_new(const point_list_t *data1, const point_list_t *data2, const gsl_interp_type *interp_type, double def_val) {
    // Check that NULL was not passed for data1, data2, or interp_type
    if (data1 == NULL || data2 == NULL || interp_type == NULL) {
        return NULL;
    }
    
    // Check that data1 and data2 are x-sorted in ascending order
    if (point_list_get_x_sorted(data1) != 1  || point_list_get_x_sorted(data2) != 1) {
        return NULL;
    }
    
    // Check that every x-value in data1 & data2 are unique within their respective point lists, return NULL if not
    if (point_list_get_x_unique(data1) != true || point_list_get_x_unique(data2) != true) {
        return NULL;
    }
    
    // Find size of data1 & data2, return NULL if either are zero
    size_t data1_size = point_list_size(data1);
    size_t data2_size = point_list_size(data2);
    if (data1_size == 0 || data2_size == 0) {
        return NULL;
    }
    
    // Create a copy of data1 to hold the merged point list
    point_list_t *merged = point_list_copy(data1);
    if (merged == NULL) {
        return NULL;
    }
    
    // Retrieve arrays for the x- & y-values of merged
    double *merged_xvalues = point_list_x_array(merged);
    double *merged_yvalues = point_list_y_array(merged);
    if (merged_xvalues == NULL || merged_yvalues == NULL) {
        free(merged_xvalues);
        free(merged_yvalues);
        return NULL;
    }
    
    // Allocate and initialize the interpolation spline & accelaration objects
    gsl_interp_accel *acc = gsl_interp_accel_alloc();
    gsl_spline *spline = gsl_spline_alloc(interp_type, data1_size);
    gsl_spline_init(spline, merged_xvalues, merged_yvalues, data1_size);
    
    // Find the min & max values of merged
    double merged_xmin = point_get_x(point_list_get_point(point_list_first(merged)));
    double merged_xmax = point_get_x(point_list_get_point(point_list_last(merged)));
    
    // Step through data2 and for each value, check if a corresponding value exists in merged; if not, interpolate the y-value and insert it into merged
    point_list_p *merged_pos = point_list_first(merged);
    point_list_p *data2_pos = point_list_first(data2);
    
    point_list_p *merged_ins = NULL;
    
    do {
        
        // Get the x-values of the current data points
        double merged_xval = point_get_x(point_list_get_point(merged_pos));
        double data2_xval = point_get_x(point_list_get_point(data2_pos));
        
        // Step through merged until the current point has an x-value >= the data2 x-value
        while (merged_xval < data2_xval) {
            merged_ins = merged_pos;
            merged_pos = point_list_next(merged_pos);
            
            // Check if merged_pos is NULL (end of list), if so, use a goto to break out of the nested loop to the finish label
            if (merged_pos == NULL) {
                goto finish;
            }
            
            // Get the next merged value
            merged_xval = point_get_x(point_list_get_point(merged_pos));
        }
        
        // Unless merged_xval == data2_xval, a new point needs to be added to data1 at the x-value of data2_xval; if data2_xval is within the range of merged, the new point is interpolated from the original merged values, otherwise the default y-value is used. Once generated, the new point is then inserted after merged_ins
        if (merged_xval != data2_xval) {
            point_t *newpoint;
            
            if (data2_xval >= merged_xmin && data2_xval <= merged_xmax) {
                // data2_xval is within the range of merged
                newpoint = point_create(data2_xval, gsl_spline_eval(spline, data2_xval, acc));
            } else {
                // data2_xval is outside the range of merged
                newpoint = point_create(data2_xval, def_val);
            }
            
            // Insert the new point at the insertion position
            point_list_ins_next(merged, merged_ins, newpoint);
            
            // If merged_ins is NULL, the insertion was at the head of the list and incrementing merged_ins needs special handeling; otherwise in this case the insertion position is incremented from the previous insertion point
            if (merged_ins == NULL) {
                merged_ins = point_list_first(merged);
            } else {
                merged_ins = point_list_next(merged_ins);
            }
        } else {
            merged_ins = merged_pos;
        }
        
    } while ((data2_pos = point_list_next(data2_pos)));
    
finish:
    while (data2_pos != NULL) {
        // Assign the default y-value to every remaining point in data2 and insert the points at the end of merged
        point_t *newpoint = point_create(point_get_x(point_list_get_point(data2_pos)), def_val);
        point_list_ins_next(merged, point_list_last(merged), newpoint);
        data2_pos = point_list_next(data2_pos);
    }
    
    /*********************************************************
     ********** THESE NEED TO BE CHANGED EVENTUALLY **********
     *********************************************************/
    
    // Check that all x-values in merged are sorted & unique and reset flags
    assert(point_list_verify_x_ascending(merged));
    assert(point_list_verify_x_unique(merged));
    
    // Cleanup
    free(merged_xvalues);
    free(merged_yvalues);
    gsl_spline_free(spline);
    gsl_interp_accel_free(acc);
    
    return merged;
}

int spectra_compare_x_points(point_list_t *data1, point_list_t *data2) {
    
    // Check that NULL was not passed for data1 or data2
    if (data1 == NULL || data2 == NULL) {
        return -1;
    }
    
    // Check that data1 and data2 are x-sorted in the same order
    if (point_list_get_x_sorted(data1) != point_list_get_x_sorted(data2) || point_list_get_x_sorted(data1) == 0) {
        return -1;
    }
    
    // Check that data1 & data2 have the same number of points
    size_t data1_size = point_list_size(data1);
    size_t data2_size = point_list_size(data2);
    if (data1_size != data2_size) {
        return -1;
    }
    
    // Step through the lists and check that each x-value is the same for both lists
    point_list_p *data1_pos = point_list_first(data1);
    point_list_p *data2_pos = point_list_first(data2);
    
    do {
        point_t *point1 = point_list_get_point(data1_pos);
        point_t *point2 = point_list_get_point(data2_pos);
        
        if (point_get_x(point1) != point_get_x(point2)) {
            return 0;
        }
        
    } while ((data1_pos = point_list_next(data1_pos)) && (data2_pos = point_list_next(data2_pos)));
    
    return 1;
}






