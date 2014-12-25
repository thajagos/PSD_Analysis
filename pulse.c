#include "pulse.h"


/***** Basic Utility Function Definitions *****/

int pulse_find_time_zero(const point_list_t *data, point_list_p **data_pos, size_t *index) {
	
	// Check that data is not NULL or of zero size
	if (data == NULL || point_list_size(data) == 0) {
		return -1;
	}
	
	// Initialize search index & position for the zero time-point
	size_t search = 0;
	point_list_p *search_p = NULL;
	
	// Step through data and find the zero time-point, if it exists
	point_list_p *position = point_list_first(data);
	//double time_point;
	int result = -1;
	
	do {
		point_t *point = point_list_get_point(position);
		//time_point = point_get_x(point);
		
		// Check if the current x-value is equal to zero
		if (point_get_x(point) == 0.0) {
			result = 0;
			search_p = position;
			break;
		} else {
			search++;
		}
		
	} while ((position = point_list_next(position)));
	
	// If a zero time-point was found, continue through the list to verify that only one zero point is present
	if (result == 0) {
		position = point_list_next(position);
		while (position != NULL) {
			point_t *point = point_list_get_point(position);
			if (point_get_x(point) == 0.0) {
				result = -1;
				break;
			}
			position = point_list_next(position);
		}
	}
	
	
	// If only one zero time-point was found, set index to the value for search
	if (result == 0) {
		// If index is not NULL, dereference it and set it to search
		if (index != NULL) {
			*index = search;
		}
		// If data_pos is not NULL, dereference it and set it to search_p
		if (data_pos != NULL) {
			*data_pos = search_p;
		}
	}
	
	return result;
}

double pulse_find_time_stepsize(const point_list_t *data, point_list_p *t_zero_p) {
	
	// Check that data is not NULL or of zero size
	if (data == NULL || point_list_size(data) == 0) {
		return NAN;
	}
	
	// Check that t_zero_p is not NULL or the last entry in data
	if (t_zero_p == NULL || point_list_next(t_zero_p) == NULL) {
		return NAN;
	}
	
	point_t *next_point = point_list_get_point(point_list_next(t_zero_p));
	
	return point_get_x(next_point);
}

point_list_t *pulse_fix_bad_time_axis(point_list_t *data, double stepsize, size_t zero_offset) {
	
	// Check that data is not NULL or of zero size
	if (data == NULL || point_list_size(data) == 0) {
		return NULL;
	}
	
	// Step through data & recalculate each x-value
	point_list_p *position = point_list_first(data);
	size_t index = 0;
	do {
		point_t *point = point_list_get_point(position);
		
		point_set_x(point, 0.0 - (( (int) zero_offset - (int) index++) * stepsize));
		
	} while ((position = point_list_next(position)));
	
	return data;
}

point_list_t *pulse_fix_bad_time_axis_new(const point_list_t *data, double stepsize, size_t zero_offset) {
	
	// Check tht data is not NULL or of zero size
	if (data == NULL || point_list_size(data) == 0) {
		return NULL;
	}
	
	// Copy the input data to a new point list
	point_list_t *fixed = point_list_copy(data);
	if (fixed == NULL) {
		return NULL;
	}
	
	// Step through the copied list & recalculate each x-value
	point_list_p *position = point_list_first(fixed);
	size_t index = 0;
	do {
		point_t *point = point_list_get_point(position);
		
		point_set_x(point, 0.0 - (( (int) zero_offset - (int) index++) * stepsize));
	} while ((position = point_list_next(position)));
	
	return fixed;
}

point_list_t *pulse_moving_window_average(point_list_t *data, size_t wsize) {
	
	// Check that data is not NULL or of zero size
	if (data == NULL || point_list_size(data) == 0) {
		return NULL;
	}
	
	// Create the point list to hold the data in the averaging window
	point_list_t *window = point_list_create();
	if (window == NULL) {
		return NULL;
	}
	
	// Prepare the list position pointers & indices
	point_list_p *data_pos = point_list_first(data);
	point_list_p *leading_pos = point_list_next(data_pos);
	size_t index = 0;
	size_t leading = 1;
	
	// Add a copy of the current point to window
	point_t *point = point_list_get_point(data_pos);
	point_list_ins_next(window, point_list_last(window), point_copy(point));
	
	do {
		
		// The head point in window should not be deleted within wsize of head of data
		if (index > wsize) {
			point_list_del_next(window, NULL);
		}
		
		// Add the a copy of the leading point(s) to window
		while ((leading - index) <= wsize && leading_pos != NULL) {
			point_t *copy = point_copy(point_list_get_point(leading_pos));
			point_list_ins_next(window, point_list_last(window), copy);
			leading_pos = point_list_next(leading_pos);
			leading++;
		}
		
		// Compute the average for the y-values in window
		point_list_p *window_pos = point_list_first(window);
		double sum = 0;
		
		do {
			sum += point_get_y(point_list_get_point(window_pos));
			
		} while ((window_pos = point_list_next(window_pos)));
		
		double average = sum / point_list_size(window);
		
		// Set the y-value of the current point to average
		point_set_y(point_list_get_point(data_pos), average);
		
		// Increment index
		index++;
		
	} while ((data_pos = point_list_next(data_pos)));
	
	// Cleanup
	point_list_decref(window);
	
	return data;
}

point_list_t *pulse_moving_window_average_new(const point_list_t *data, size_t wsize) {
	
	// Check that data is not NULL or of zero size
	if (data == NULL || point_list_size(data) == 0) {
		return NULL;
	}
	
	// Create the new point list to hold the averaged data
	point_list_t *averaged = point_list_create();
	if (averaged == NULL) {
		return NULL;
	}
	
	// Create the point list to hold the data in the averaging window
	point_list_t *window = point_list_create();
	if (window == NULL) {
		point_list_decref(averaged);
		return NULL;
	}
	
	// Prepare the list position pointers & indices
	point_list_p *data_pos = point_list_first(data);
	point_list_p *leading_pos = point_list_next(data_pos);
	size_t index = 0;
	size_t leading = 1;
	
	// Add the current point to window
	point_t *point = point_incref(point_list_get_point(data_pos));
	point_list_ins_next(window, point_list_last(window), point);
	
	do {
		
		// The head point in window should not be deleted within wsize of the head of data
		if (index > wsize) {
			point_list_del_next(window, NULL);
		}
		
		// Add the leading point(s) to window
		while ((leading - index) <= wsize && leading_pos != NULL) {
			point = point_incref(point_list_get_point(leading_pos));
			point_list_ins_next(window, point_list_last(window), point);
			leading_pos = point_list_next(leading_pos);
			leading++;
		}
		
		// Compute the average for the y-values in window
		point_list_p *window_pos = point_list_first(window);
		double sum = 0;
		
		do {
			sum += point_get_y(point_list_get_point(window_pos));
			
		} while ((window_pos = point_list_next(window_pos)));
		
		double average = sum / point_list_size(window);
		
		// Create a copy of the current point, change it's y-value to average, then insert it at the end of averaged
		point_t *copy = point_copy(point_list_get_point(data_pos));
		point_set_y(copy, average);
		point_list_ins_next(averaged, point_list_last(averaged), copy);
		
		// Increment index
		index++;
		
	} while ((data_pos = point_list_next(data_pos)));
	
	// Cleanup
	point_list_decref(window);
	
	return averaged;
}

point_list_t *pulse_add(point_list_t *data1, const point_list_t *data2) {
	
	// Check that data1 & data2 are not NULL, and that data1 is not of zero size
	if (data1 == NULL || data2 == NULL || point_list_size(data1) == 0) {
		return NULL;
	}
	
	// Check that both data1 & data2 are the same size
	if (point_list_size(data1) != point_list_size(data2)) {
		return NULL;
	}
	
	// Step through data1 & data2, first check that every x-value is identical between the two, then add their y-values together and update the y-value of the point in data1
	point_list_p *pos1 = point_list_first(data1);
	point_list_p *pos2 = point_list_first(data2);
	
	do {
		point_t *point1 = point_list_get_point(pos1);
		point_t *point2 = point_list_get_point(pos2);
		
		if (point_get_x(point1) != point_get_x(point2)) {
			return NULL;
		} else {
			double result = point_get_y(point1) + point_get_y(point2);
			point_set_y(point1, result);
		}
		
	} while ((pos1 = point_list_next(pos1)) && (pos2 = point_list_next(pos2)));
	
	return data1;
}

point_list_t *pulse_add_new(const point_list_t *data1, const point_list_t *data2) {
	
	// Check that data1 & data2 are not NULL, and that data1 is not of zero size
	if (data1 == NULL || data2 == NULL || point_list_size(data1) == 0) {
		return NULL;
	}
	
	// Check that both data1 & data2 are of the same size
	if (point_list_size(data1) != point_list_size(data2)) {
		return NULL;
	}
	
	// Create a new point list to hold the result of adding data1 & data2
	point_list_t *added = point_list_create();
	if (added == NULL) {
		return NULL;
	}
	
	// Step through data1 & data2, first check that every x-value is identical between the two, then add their y-values together and insert a new point with the result into added
	point_list_p *pos1 = point_list_first(data1);
	point_list_p *pos2 = point_list_first(data2);
	
	do {
		point_t *point1 = point_list_get_point(pos1);
		point_t *point2 = point_list_get_point(pos2);
		
		if (point_get_x(point1) != point_get_x(point2)) {
			point_list_decref(added);
			return NULL;
		} else {
			double result = point_get_y(point1) + point_get_y(point2);
			point_t *newpoint = point_create(point_get_x(point1), result);
			point_list_ins_next(added, point_list_last(added), newpoint);
		}
		
	} while ((pos1 = point_list_next(pos1)) && (pos2 = point_list_next(pos2)));
	
	return added;
}

point_list_t *pulse_subtract(point_list_t *data1, const point_list_t *data2) {
	
	// Check that data1 & data2 are not NULL, and that data1 is not of zero size
	if (data1 == NULL || data2 == NULL || point_list_size(data1) == 0) {
		return NULL;
	}
	
	// Check that both data1 & data2 are the same size
	if (point_list_size(data1) != point_list_size(data2)) {
		return NULL;
	}
	
	// Step through data1 & data2, first check that every x-value is identical between the two, then subtract their y-values and update the y-value of the point in data1
	point_list_p *pos1 = point_list_first(data1);
	point_list_p *pos2 = point_list_first(data2);
	
	do {
		point_t *point1 = point_list_get_point(pos1);
		point_t *point2 = point_list_get_point(pos2);
		
		if (point_get_x(point1) != point_get_x(point2)) {
			return NULL;
		} else {
			double result = point_get_y(point1) - point_get_y(point2);
			point_set_y(point1, result);
		}
		
	} while ((pos1 = point_list_next(pos1)) && (pos2 = point_list_next(pos2)));
	
	return data1;
}

point_list_t *pulse_subtract_new(const point_list_t *data1, const point_list_t *data2) {
	
	// Check that data1 & data2 are not NULL, and that data1 is not of zero size
	if (data1 == NULL || data2 == NULL || point_list_size(data1) == 0) {
		return NULL;
	}
	
	// Check that both data1 & data2 are of the same size
	if (point_list_size(data1) != point_list_size(data2)) {
		return NULL;
	}
	
	// Create a new point list to hold the result of subtracting data2 from data1
	point_list_t *subtracted = point_list_create();
	if (subtracted == NULL) {
		return NULL;
	}
	
	// Step through data1 & data2, first check that every x-value is identical between the two, then subtract their y-values and insert a new point with the result into subtracted
	point_list_p *pos1 = point_list_first(data1);
	point_list_p *pos2 = point_list_first(data2);
	
	do {
		point_t *point1 = point_list_get_point(pos1);
		point_t *point2 = point_list_get_point(pos2);
		
		if (point_get_x(point1) != point_get_x(point2)) {
			point_list_decref(subtracted);
			return NULL;
		} else {
			double result = point_get_y(point1) - point_get_y(point2);
			point_t *newpoint = point_create(point_get_x(point1), result);
			point_list_ins_next(subtracted, point_list_last(subtracted), newpoint);
		}
		
	} while ((pos1 = point_list_next(pos1)) && (pos2 = point_list_next(pos2)));
	
	return subtracted;
}

point_list_t *pulse_multiply(point_list_t *data1, const point_list_t *data2) {
	
	// Check that data1 & data2 are not NULL, and that data1 is not of zero size
	if (data1 == NULL || data2 == NULL || point_list_size(data1) == 0) {
		return NULL;
	}
	
	// Check that both data1 & data2 are of the same size
	if (point_list_size(data1) != point_list_size(data2)) {
		return NULL;
	}
	
	// Step through data1 & data2, first check that every x-value is identical between the two, then multiply their y-values together and update the y-value of the point in data1
	point_list_p *pos1 = point_list_first(data1);
	point_list_p *pos2 = point_list_first(data2);
	
	do {
		point_t *point1 = point_list_get_point(pos1);
		point_t *point2 = point_list_get_point(pos2);
		
		if (point_get_x(point1) != point_get_x(point2)) {
			return NULL;
		} else {
			double result = point_get_y(point1) * point_get_y(point2);
			point_set_y(point1, result);
		}
		
	} while ((pos1 = point_list_next(pos1)) && (pos2 = point_list_next(pos2)));
	
	return data1;
}

point_list_t *pulse_multiply_new(const point_list_t *data1, const point_list_t *data2) {
	
	// Check that data1 & data2 are not NULL, and that data1 is not of zero size
	if (data1 == NULL || data2 == NULL || point_list_size(data1) == 0) {
		return NULL;
	}
	
	// Check that both data1 & data2 are of the same size
	if (point_list_size(data1) != point_list_size(data2)) {
		return NULL;
	}
	
	// Create a new point list to hold the result of multiplying data1 & data2
	point_list_t *multiplied = point_list_create();
	if (multiplied == NULL) {
		return NULL;
	}
	
	
	// Step throuh data1 & data2, first check that every x-value is identical between the two, then multiply their y-values together and insert a new point with the result into multiplied
	point_list_p *pos1 = point_list_first(data1);
	point_list_p *pos2 = point_list_first(data2);
	
	do {
		point_t *point1 = point_list_get_point(pos1);
		point_t *point2 = point_list_get_point(pos2);
		
		if (point_get_x(point1) != point_get_x(point2)) {
			point_list_decref(multiplied);
			return NULL;
		} else {
			double result = point_get_y(point1) * point_get_y(point2);
			point_t *newpoint = point_create(point_get_x(point1), result);
			point_list_ins_next(multiplied, point_list_last(multiplied), newpoint);
		}
		
	} while ((pos1 = point_list_next(pos1)) && (pos2 = point_list_next(pos2)));
	
	return multiplied;
}

point_list_t *pulse_divide(point_list_t *data1, const point_list_t *data2) {
	
	// Check that data1 & data2 are not NULL, and that data1 is not of zero size
	if (data1 == NULL || data2 == NULL || point_list_size(data1) == 0) {
		return NULL;
	}
	
	// Check that both data1 & data2 are the same size
	if (point_list_size(data1) != point_list_size(data2)) {
		return NULL;
	}
	
	// Step through data1 & data2, first check that every x-value is identical between the two, then divide their y-values and update the y-value of the point in data1
	point_list_p *pos1 = point_list_first(data1);
	point_list_p *pos2 = point_list_first(data2);
	
	do {
		point_t *point1 = point_list_get_point(pos1);
		point_t *point2 = point_list_get_point(pos2);
		
		if (point_get_x(point1) != point_get_x(point2)) {
			return NULL;
		} else {
			double result = point_get_y(point1) / point_get_y(point2);
			point_set_y(point1, result);
		}
		
	} while ((pos1 = point_list_next(pos1)) && (pos2 = point_list_next(pos2)));
	
	return data1;
}

point_list_t *pulse_divide_new(const point_list_t *data1, const point_list_t *data2) {
	
	// Check that data1 & data2 are not NULL, and that data1 is not of zero size
	if (data1 == NULL || data2 == NULL || point_list_size(data1) == 0) {
		return NULL;
	}
	
	// Check that both data1 & data2 are of the same size
	if (point_list_size(data1) != point_list_size(data2)) {
		return NULL;
	}
	
	// Create a new point list to hold the result of dividing data1 by data2
	point_list_t *divided = point_list_create();
	if (divided == NULL) {
		return NULL;
	}
	
	// Step through data1 & data2, first check that every x-value is identical between the two, then divide their y-values and insert a new point with the result into divided
	point_list_p *pos1 = point_list_first(data1);
	point_list_p *pos2 = point_list_first(data2);
	
	do {
		point_t *point1 = point_list_get_point(pos1);
		point_t *point2 = point_list_get_point(pos2);
		
		if (point_get_x(point1) != point_get_x(point2)) {
			point_list_decref(divided);
			return NULL;
		} else {
			double result = point_get_y(point1) / point_get_y(point2);
			point_t *newpoint = point_create(point_get_x(point1), result);
			point_list_ins_next(divided, point_list_last(divided), newpoint);
		}
		
	} while ((pos1 = point_list_next(pos1)) && (pos2 = point_list_next(pos2)));
	
	return divided;
}

point_list_t *pulse_add_value(point_list_t *data, double value) {
	
	// Check that data is not NULL or of zero size
	if (data == NULL || point_list_size(data) == 0) {
		return NULL;
	}
	
	// Step through data and add value to each y-value
	point_list_p *position = point_list_first(data);
	do {
		point_t *point = point_list_get_point(position);
		double result = value + point_get_y(point);
		point_set_y(point, result);
		
	} while ((position = point_list_next(position)));
	
	return data;
}

point_list_t *pulse_add_value_new(const point_list_t *data, double value) {
	
	// Check that data is not NULL or of zero size
	if (data == NULL || point_list_size(data) == 0) {
		return NULL;
	}
	
	// Create a new point list to hold the result of adding value to each y-value of data
	point_list_t *added = point_list_create();
	if (added == NULL) {
		return NULL;
	}
	
	// Step through data and add value to each y-value, then create a new point and insert it into added
	point_list_p *position = point_list_first(data);
	do {
		point_t *point = point_list_get_point(position);
		double result = value + point_get_y(point);
		
		point_t *newpoint = point_create(point_get_x(point), result);
		point_list_ins_next(added, point_list_last(added), newpoint);
		
	} while ((position = point_list_next(position)));
	
	return added;
}

point_list_t *pulse_multiply_value(point_list_t *data, double value) {
	
	// Check that data is not NULL or of zero size
	if (data == NULL || point_list_size(data) == 0) {
		return NULL;
	}
	
	// Step through data and multiply value with each y-value
	point_list_p *position = point_list_first(data);
	do {
		point_t *point = point_list_get_point(position);
		double result = value * point_get_y(point);
		point_set_y(point, result);
		
	} while ((position = point_list_next(position)));
	
	return data;
}

point_list_t *pulse_multiply_value_new(const point_list_t *data, double value) {
	
	// Check that data is not NULL or of zero size
	if (data == NULL || point_list_size(data) == 0) {
		return NULL;
	}
	
	// Create a new point list to hold the result of multiplying value with each y-value of data
	point_list_t *multiplied = point_list_create();
	if (multiplied == NULL) {
		return NULL;
	}
	
	// Step through data and multiply value with each y-value, then create a new point and insert it into multiplied
	point_list_p *position = point_list_first(data);
	do {
		point_t *point = point_list_get_point(position);
		double result = value * point_get_y(point);
		
		point_t *newpoint = point_create(point_get_x(point), result);
		point_list_ins_next(multiplied, point_list_last(multiplied), newpoint);
		
	} while ((position = point_list_next(position)));
	
	return multiplied;
}

point_list_t *pulse_differentiate(point_list_t *data) {
	
	// Check that data is not NULL or of size zero
	if (data == NULL || point_list_size(data) == 0) {
		return NULL;
	}
	
	// Set up the x & y-value double & position pointer
	double xprev, yprev, xcurr, ycurr;
	point_list_p *position = point_list_first(data);
	
	// Get the point data for the first point, then advance the position pointer
	point_t *point = point_list_get_point(position);
	xprev = point_get_x(point);
	yprev = point_get_y(point);
	position = point_list_next(position);
	
	// Step through data and, using the previous point, calculate the derivative for that point
	if (position == NULL) {
		return NULL;
	} else {
		
		do {
			
			// Store the x & y-values for the current point
			point = point_list_get_point(position);
			xcurr = point_get_x(point_list_get_point(position));
			ycurr = point_get_y(point_list_get_point(position));
			
			// Calculate the derivative for the current point & update the value of the current point 
			double deriv = (ycurr - yprev) / (xcurr - xprev);
			point_set_y(point, deriv);
			
			// Copy the current x & y-values over the previous ones
			xprev = xcurr;
			yprev = ycurr;
			
		} while ((position = point_list_next(position)));
	}
	
	return data;
}

point_list_t *pulse_differentiate_new(const point_list_t *data) {
	
	// Check that data is not NULL or of zero size
	if (data == NULL || point_list_size(data) == 0) {
		return NULL;
	}
	
	// Create a new point list to hold the derivative of data
	point_list_t *derivative = point_list_create();
	if (derivative == NULL) {
		return NULL;
	}
	
	// Set up the x & y-value doubles & postion pointer
	double xprev, yprev, xcurr, ycurr;
	point_list_p *position = point_list_first(data);
	
	// Get the point data for the first point, then advance the position pointer
	xprev = point_get_x(point_list_get_point(position));
	yprev = point_get_y(point_list_get_point(position));
	position = point_list_next(position);
	
	// Step through data and, using the previous point, calculate the derivative for that point
	if (position == NULL) {
		point_list_decref(derivative);
		return NULL;
	} else {
		
		do {
			
			// Store the x & y-values for the current point
			xcurr = point_get_x(point_list_get_point(position));
			ycurr = point_get_y(point_list_get_point(position));
			
			// Calculate the derivative for the current point & add the corresponding point to the derivative point list
			double deriv = (ycurr - yprev) / (xcurr - xprev);
			point_list_ins_next(derivative, point_list_last(derivative), point_create(xcurr, deriv));
			
			// Copy the current x & y-values over the previous ones
			xprev = xcurr;
			yprev = ycurr;
			
		} while ((position = point_list_next(position)));		
	}
	
	return derivative;
}

point_list_t *pulse_integrate(point_list_t *data) {
	
	// Check tht data is not NULL or of zero size
	if (data == NULL || point_list_size(data) == 0) {
		return NULL;
	}
	
	// Step through data and calculate the running sum for each data oint
	point_list_p *position = point_list_first(data);
	double sum = 0.0;
	if (position == NULL) {
		return NULL;
	} else {
		
		do {
			
			// Add the current y-value to the running sum
			point_t *point = point_list_get_point(position);
			sum += point_get_y(point);
			
			// Change the y-value of point to sum
			point_set_y(point, sum);
			
			
		} while ((position = point_list_next(position)));
	}
	
	return data;
}

point_list_t *pulse_integrate_new(const point_list_t *data) {
	
	// Check that data is not NULL or of zero size
	if (data == NULL || point_list_size(data) == 0) {
		return NULL;
	}
	
	// Create a new point list to hold the integral of data
	point_list_t *integral = point_list_create();
	if (integral == NULL) {
		return NULL;
	}
	
	// Step through data and calculate the running sum for each data point
	point_list_p *position = point_list_first(data);
	double sum = 0.0;
	if (position == NULL) {
		point_list_decref(integral);
		return NULL;
	} else {
		
		do {
			
			// Add the current y-value to the running sum;
			point_t *point = point_list_get_point(position);
			sum += point_get_y(point);
			
			// Create a new point with the current x-value and sum for its y-value, then add it to integral
			point_t *newpoint = point_create(point_get_x(point), sum);
			point_list_ins_next(integral, point_list_last(integral), newpoint);
			
		} while ((position = point_list_next(position)));
	}
	
	return integral;
}

point_list_t *pulse_generate_function(double xstart, double stepsize, size_t n, size_t argc, double (*func)(double xval, size_t argc, va_list ap), ...) {
	
	// Check that func is not null
	if (func == NULL) {
		return NULL;
	}
	
	// Create a new point list to hold the generated data
	point_list_t *data = point_list_create();
	if (data == NULL) {
		return NULL;
	}
	
	// Declare the variable argument list
	va_list ap;
	
	// Calculate the data points using func
	for (size_t i = 0; i < n; i++) {

		// Reposition ap at the beginning of the argument list
		va_start(ap, func);
		
		// Calculate a new y-value from the current value of xstart
		double result = func(xstart, argc, ap);
		
		// Create a new point at (xstart, result) and insert it at the end of data
		point_t *point = point_create(xstart, result);
		point_list_ins_next(data, point_list_last(data), point);
		
		// Increment xstart
		xstart += stepsize;
	}
	
	
	// Close the variable argument list
	va_end(ap);
	
	return data;
}

point_list_t *pulse_generate_function_for_existing(const point_list_t *data, size_t argc, double (*func)(double xval, size_t argc, va_list ap), ...) {
	
	// Check that data & func are not NULL, and that data is not of zero size
	if (data == NULL || func == NULL || point_list_size(data) == 0) {
		return NULL;
	}
	
	// Create a new point list to hold the generated function data
	point_list_t *new = point_list_create();
	if (new == NULL) {
		return NULL;
	}
	
	// Declare the variable argument list
	va_list ap;
	
	// Step through data and for each x-value, generate a new point using func and insert it into new
	point_list_p *position = point_list_first(data);
	do {
		// Reposition ap at the the beginning of the argument list
		va_start(ap, func);
		
		double xval = point_get_x(point_list_get_point(position));
		point_t *newpoint = point_create(xval, func(xval, argc, ap));
		point_list_ins_next(new, point_list_last(new), newpoint);
		
	} while ((position = point_list_next(position)));
	
	// Close the variable argument list
	va_end(ap);
	
	return new;
}


/***** Trigger Object & Function Definitions *****/

typedef struct pulse_trig_t_ {
	// Public members
	point_list_t *pulse;
	point_list_p *edge;
	point_list_p *max;
	double threshold;
	double baseline;
	// Private members
	size_t ref_count;
} pulse_trig_t_;

static pulse_trig_t_ *pulse_trig_ctor() {
	
	// Allocate storage for the new trigger object
	pulse_trig_t_ *trigger = malloc(sizeof(pulse_trig_t_));
	if (trigger == NULL) {
		return NULL;
	}
	
	// Initialize the object with default values
	trigger->pulse = NULL;
	trigger->edge = NULL;
	trigger->max = NULL;
	trigger->threshold = NAN;
	trigger->baseline = NAN;
	trigger->ref_count = 1;
	
	return trigger;
}

pulse_trig_t *pulse_trig_create() {
	
	return (pulse_trig_t *) pulse_trig_ctor();
}

pulse_trig_t *pulse_trig_incref(pulse_trig_t *trigger_) {
	
	pulse_trig_t_ *trigger = (pulse_trig_t_ *) trigger_;
	trigger->ref_count++;
	
	return trigger_;
}

static void pulse_trig_dtor(pulse_trig_t_ *trigger) {
	
	if (--trigger->ref_count == 0) {
		if (trigger->pulse) {
			point_list_decref(trigger->pulse);
		}
		free(trigger);
	}
}

void pulse_trig_decref(pulse_trig_t *trigger_) {
	
	pulse_trig_t_ *trigger = (pulse_trig_t_ *) trigger_;
	pulse_trig_dtor(trigger);

}

int pulse_trig_leading_edge(point_list_t *data, pulse_trig_t **trig_p, double threshold) {
	
	// Check that data & trig_p are not NULL, and that data is not of zero size
	if (data == NULL || trig_p == NULL ||  point_list_size(data) == 0) {
		return -1;
	}
	
	// Step through data, and find the first point whose y-value is greater than threshold
	point_list_p* position = point_list_first(data);
	do {
		point_t *point = point_list_get_point(position);
		
		if (point_get_y(point) > threshold) {
			break;
		}
		
	} while ((position = point_list_next(position)));
	
	// If position is NULL, the end of data was reached before the trigger condition was met, and no trigger was found, so return 0
	if (position == NULL) {
		return 0;
	}
	
	// Create a new default trigger object & set the values for pulse, edge, & threshold
	pulse_trig_t_ *trigger = pulse_trig_ctor();
	trigger->pulse = point_list_incref(data);
	trigger->edge = position;
	trigger->threshold = threshold;
	
	// Update trig_p with the address of trigger
	*trig_p = (pulse_trig_t *) trigger;
	
	return 1;
}


/***** Peak Finding Function Definitions *****/

point_list_p *pulse_find_peak_simple(const point_list_t *data, point_list_p *start, double threshold) {
	
	// Check that data & start are not NULL, and that data is not of zero size
	if (data == NULL || start == NULL || point_list_size(data) == 0) {
		return NULL;
	}
	
	// Beginning at start, step through data and find the first occurance of the highest y-value in the subsequent continuous series of points whose y-values are all greater than threshold
	point_list_p *peak = start;
	point_list_p *position = start;
	do {
		point_t *point = point_list_get_point(position);
		
		// Ensure that the current y-value is greater than the threshold, break out of the loop otherwise
		if (point_get_y(point) <= threshold) {
			break;
		}
		
		// Check if the current y-value of position is greater than the y-value of peak, update peak if so
		if (point_get_y(point) > point_get_y(point_list_get_point(peak))) {
			peak = position;
		}
		
	} while ((position = point_list_next(position)));
	
	return peak;
}

point_list_p *pulse_trig_find_peak_simple(const pulse_trig_t *trigger) {
	
	// Check that trigger & trigger->edge are not NULL, and that trigger->threshold is not NAN
	if (trigger == NULL || trigger->edge == NULL || trigger->threshold == NAN) {
		return NULL;
	}
	
	// Beginning at trigger->edge, step through the associated data and find the first occurance of the highest y-value before the next occurance of a y-value less than threshold
	point_list_p *position = trigger->edge;
	point_list_p *peak = trigger->edge;
	do {
		point_t *point = point_list_get_point(position);
		
		// Ensure that the current y-value is greater than the threshold, break out of the loop otherwise
		if (point_get_y(point) < trigger->threshold) {
			break;
		}
		
		// Check if the current y-value of position is greater than the y-vlue of peak, update peak if so
		if (point_get_y(point) > point_get_y(point_list_get_point(peak))) {
			peak = position;
		}
		
	} while ((position = point_list_next(position)));
	
	return peak;
}

/*
point_list_t *pulse_trig_find_peak_multiple(const pulse_trig_t *trigger, double second_thresh) {
	
	// Check that trigger & trigger->edge are not NULL
	if (trigger == NULL || trigger->edge == NULL) {
		return NULL;
	}
	
	// Check that trigger->threshold & second_thresh are not NAN
	if (trigger->threshold = NAN || second_thresh == NAN) {
		return NULL;
	}
	
	// Allocate a new point list to hold the found peaks
	
	// Beginning at trigger->edge, search for peaks within the associated data
	
	
	
	
}
*/






