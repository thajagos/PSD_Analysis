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

point_list_p *pulse_get_point_for_xval(const point_list_t *list, double xval) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return NULL;
	}
	
	// Check that the size of list is not zero
	if (point_list_size(list) == 0) {
		return NULL;
	}
	
	// Step through list to find the point corresponding to xval
	point_list_p *position = point_list_first(list);
	do {
		
		if (point_list_get_point_x(position) == xval) {
			break;
		}

	} while ((position = point_list_next(position)));
	
	return position;
}


/***** Pulse Filter Function Definitions *****/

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


/***** Pulse Trigger Function Definitions *****/

point_list_p *pulse_trigger_leading_edge(point_list_p *position, double threshold) {
	
	// Check that position is not NULL
	if (position == NULL) {
		return NULL;
	}
	
	// Starting at position, find the first point whose y-value is greater than threshold
	do {
		point_t *point = point_list_get_point(position);
		
		if (point_get_y(point) > threshold) {
			break;
		}
		
	} while ((position = point_list_next(position)));
	
	return position;
}

point_list_p *pulse_trigger_falling_edge(point_list_p *position, double threshold) {
	
	// Check that position is not NULL
	if (position == NULL) {
		return NULL;
	}
	
	// Starting at position, find the first point whose y-value is less than threshold
	do {
		point_t *point = point_list_get_point(position);
		
		if (point_get_y(point) < threshold) {
			break;
		}
		
	} while ((position = point_list_next(position)));
	
	return position;
}

point_list_p *pulse_trigger_zero_crossing(point_list_p *position) {
	
	// Check that position is not NULL
	if (position == NULL) {
		return NULL;
	}
	
	// Get the sign value of the initial point
	point_t *initial = point_list_get_point(position);
	bool initial_is_negative = signbit(point_get_y(initial)) ? true : false;
	//bool initial_is_negative = point_get_y(initial) <= 0 ? true : false;
	
	// Starting at position, find the first point where the sign of the y-value changes
	
	do {
		point_t *point = point_list_get_point(position);
		
		bool point_is_negative = signbit(point_get_y(point)) ? true : false;
		//bool point_is_negative = point_get_y(point) <= 0 ? true : false;
		
		if (point_is_negative != initial_is_negative) {
			break;
		}
		
	} while ((position = point_list_next(position)));
	
	return position;
}

point_list_p *pulse_trigger_continue_n_points(point_list_p *position, size_t n) {
	
	while (n-- > 0) {
		
		// Check that position is not NULL
		if (position == NULL) {
			return NULL;
		}
		
		position = point_list_next(position);
	}
	
	return position;
}


/***** Pulse Calculation Function Definitions *****/

double pulse_calc_average(point_list_p *position, point_list_p *end) {
	
	// Check that position is not NULL
	if (position == NULL) {
		return NAN;
	}
	
	double y_sum = point_list_get_point_y(position);
	
	size_t n = 1;
	
	while ((position = point_list_next(position)) != end) {
		
		// Check if the end of the list was reached before finding end
		if (position == NULL) {
			return NAN;
		}
		
		y_sum += point_list_get_point_y(position);
		n++;
		
	}
	
	return y_sum / n;
}

double pulse_calc_integrate(point_list_p *position, point_list_p *end) {
	
	// Check that position is not NULL
	if (position == NULL) {
		return NAN;
	}
	
	// Check that there are at least two points to integrate
	if (point_list_next(position) == NULL) {
		return NAN;
	}
	
	// Get the x & y-values at the starting position
	double x_prev = point_list_get_point_x(position);
	double y_prev = point_list_get_point_y(position);
	
	
	// Step through the list and calculate the area of each trapezoid
	double x_curr, y_curr;
	double integral = 0.0;
	
	while ((position = point_list_next(position)) != end) {
		
		// Check if the end of the list was reached before finding end
		if (position == NULL) {
			return NAN;
		}
		
		x_curr = point_list_get_point_x(position);
		y_curr = point_list_get_point_y(position);
		
		integral += (x_curr - x_prev) * ((y_prev + y_curr) / 2);
		
		x_prev = x_curr;
		y_prev = y_curr;
		
	}
	
	return integral;
}

double pulse_calc_integrate_over_baseline(point_list_p *position, point_list_p *end, double baseline) {
	
	// Check that position is not NULL'
	if (position == NULL) {
		return NAN;
	}
	
	// Check that there are at least two points to integrate
	if (point_list_next(position) == NULL) {
		return NAN;
	}
	
	// Get the x & y-values at the starting position
	double x_prev = point_list_get_point_x(position);
	double y_prev = point_list_get_point_y(position) - baseline;
	
	
	// Step through the list and calculate the area of each trapezoid
	double x_curr, y_curr;
	double integral = 0.0;
	
	while ((position = point_list_next(position)) != end) {
		
		// Check if the end of the list was reached before finding end
		if (position == NULL) {
			return NAN;
		}
		
		x_curr = point_list_get_point_x(position);
		y_curr = point_list_get_point_y(position) - baseline;
		
		integral += (x_curr - x_prev) * ((y_prev + y_curr) / 2);
		
		x_prev = x_curr;
		y_prev = y_curr;
		
	}
	
	return integral;
}



/***** Trigger Object & Function Definitions *****/

struct pulse_trig_t {
	point_list_t *pulse;
	point_list_p *edge;
	point_list_p *max;
	double threshold;
	double baseline;
	size_t ref_count;
};


pulse_trig_t *pulse_trig_create() {
	
	// Allocate storage for the new trigger object
	pulse_trig_t *trigger = malloc(sizeof(pulse_trig_t));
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

pulse_trig_t *pulse_trig_incref(pulse_trig_t *trigger) {
	trigger->ref_count++;
	return trigger;
}

void pulse_trig_decref(pulse_trig_t *trigger) {
	
	if (--trigger->ref_count == 0) {
		if (trigger->pulse) {
			point_list_decref(trigger->pulse);
		}
		free(trigger);
	}
}

point_list_t *pulse_trig_get_pulse(pulse_trig_t *trigger) {
	return trigger->pulse;
}

point_list_p *pulse_trig_get_edge(pulse_trig_t *trigger) {
	return trigger->edge;
}

point_list_p *pulse_trig_get_max(pulse_trig_t *trigger) {
	return trigger->max;
}

double pulse_trig_get_threshold(pulse_trig_t *trigger) {
	return trigger->threshold;
}

double pulse_trig_get_baseline(pulse_trig_t *trigger) {
	return trigger->baseline;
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
	pulse_trig_t *trigger = pulse_trig_create();
	trigger->pulse = point_list_incref(data);
	trigger->edge = position;
	trigger->threshold = threshold;
	
	// Update trig_p with the address of trigger
	*trig_p = trigger;
	
	return 1;
}


/***** Peak Object & Function Declarations *****/

struct pulse_peak_t {
	point_list_p *takeoff;
	point_list_p *apex;
	point_list_p *touchdown;
	size_t ref_count;
};


pulse_peak_t *pulse_peak_create(point_list_p *takeoff, point_list_p *apex, point_list_p *touchdown) {
	
	// Allocate storage for the new peak object
	pulse_peak_t *peak = malloc(sizeof(pulse_peak_t));
	if (peak == NULL) {
		return NULL;
	}
	
	// Initialize the object with default values
	peak->takeoff = takeoff;
	peak->apex = apex;
	peak->touchdown = touchdown;
	peak->ref_count = 1;
	
	return peak;
}

pulse_peak_t *pulse_peak_incref(pulse_peak_t *peak) {
	peak->ref_count++;
	return peak;
}

void pulse_peak_decref(pulse_peak_t *peak) {
	
	if (--peak->ref_count == 0) {
		free(peak);
	}
}

point_list_p *pulse_peak_get_takeoff(pulse_peak_t *peak) {
	return peak->takeoff;
}

point_list_p *pulse_peak_get_apex(pulse_peak_t *peak) {
	return peak->apex;
}

point_list_p *pulse_peak_get_touchdown(pulse_peak_t *peak) {
	return peak->touchdown;
}

pulse_peak_t *pulse_peak_copy(const pulse_peak_t *peak) {
	
	// Allocate storage for the new peak object
	pulse_peak_t *newpeak = malloc(sizeof(pulse_peak_t));
	if (newpeak == NULL) {
		return NULL;
	}
	
	// Copy values from peak to newpeak
	newpeak->takeoff = peak->takeoff;
	newpeak->apex = peak->apex;
	newpeak->touchdown = peak->touchdown;
	
	// Initialize the reference count
	newpeak->ref_count = 1;
	
	return newpeak;
}


/***** Peak List Object & Function Declarations *****/

struct pulse_peak_list_t {
	llist_t *peaks;
	size_t ref_count;
};

pulse_peak_list_t *pulse_peak_list_create() {
	
	// Allocate storage for the new peak list object
	pulse_peak_list_t *list = malloc(sizeof(pulse_peak_list_t));
	if (list == NULL) {
		return NULL;
	}
	
	// Initialize the each member with default values
	list->ref_count = 1;
	
	// Create llist_t object for peaks, if unsuccessful free list and return NULL
	if ((list->peaks = llist_create( (void (*)(void *)) pulse_peak_decref)) == NULL) {
		free(list);
		return NULL;
	}
	
	return list;
}

pulse_peak_list_t *pulse_peak_list_incref(pulse_peak_list_t *list) {
	list->ref_count++;
	return list;
}

void pulse_peak_list_decref(pulse_peak_list_t *list) {
	if (--list->ref_count == 0) {
		llist_decref(list->peaks);
		free(list);
	}
}

size_t pulse_peak_list_size(const pulse_peak_list_t *list) {
	return llist_size(list->peaks);
}

pulse_peak_list_p *pulse_peak_list_first(const pulse_peak_list_t *list) {
	return (pulse_peak_list_p *) llist_head(list->peaks);
}

pulse_peak_list_p *pulse_peak_list_next(const pulse_peak_list_p *position) {
	return (pulse_peak_list_p *) llist_next( (llist_element_t *) position);
}

pulse_peak_list_p *pulse_peak_list_last(const pulse_peak_list_t *list) {
	return (pulse_peak_list_p *) llist_tail(list->peaks);
}

int pulse_peak_list_ins_next(pulse_peak_list_t *list, pulse_peak_list_p *position, pulse_peak_t *peak) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_ins_next(list->peaks, element, peak);
}

int pulse_peak_list_rem_next(pulse_peak_list_t *list, pulse_peak_list_p *position, pulse_peak_t **peak) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_rem_next(list->peaks, element, (void **) peak);
}

int pulse_peak_list_del_next(pulse_peak_list_t *list, pulse_peak_list_p *position) {
	llist_element_t *element = (llist_element_t *) position;
	return llist_del_next(list->peaks, element);
}

pulse_peak_t *pulse_peak_list_get_peak(const pulse_peak_list_p *position) {
	llist_element_t *element = (llist_element_t *) position;
	return (pulse_peak_t *) llist_data(element);
}

pulse_peak_list_t *pulse_peak_list_copy(const pulse_peak_list_t *list) {
	
	// Allocate the new peak list object
	pulse_peak_list_t *newlist = pulse_peak_list_create();
	if (newlist == NULL) {
		return NULL;
	}
	
	// Step through list and copy each peak to newlist
	pulse_peak_list_p *position = pulse_peak_list_first(list);
	do {
		pulse_peak_t *copy = pulse_peak_copy(pulse_peak_list_get_peak(position));
		pulse_peak_list_ins_next(newlist, pulse_peak_list_last(newlist), copy);
		
	} while ((position = pulse_peak_list_next(position)));
	
	return newlist;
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

/*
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
		
		// Check if the current y-value of position is greater than the y-value of peak, update peak if so
		if (point_get_y(point) > point_get_y(point_list_get_point(peak))) {
			peak = position;
		}
		
	} while ((position = point_list_next(position)));
	
	return peak;
}
*/

pulse_peak_t *pulse_trig_find_peak_simple(const pulse_trig_t *trigger) {
	
	// Check that trigger & trigger->edge are not NULL, and that trigger->threshold is not NAN
	if (trigger == NULL || trigger->edge == NULL || trigger->threshold == NAN) {
		return NULL;
	}
	
	// Beginning at trigger->edge, step through the associated data and find te first occurance of the highest y-value before the next occurance of a y-value less than threshold
	point_list_p *position = trigger->edge;
	point_list_p *apex = trigger->edge;
	point_list_p *prev = NULL;
	do {
		double yval = point_list_get_point_y(position);
		
		// Ensure that yval is greater than the threshold, break out of the loop otherwise
		if (yval < trigger->threshold) {
			break;
		}
		
		// Check if yval is greater than the y-value of apex, update apex if so
		if (yval > point_list_get_point_y(apex)) {
			apex = position;
		}
		
		prev = position;
		
	} while ((position = point_list_next(position)));
	
	return pulse_peak_create(trigger->edge, apex, prev);
}




pulse_peak_list_t *pulse_trig_find_peak_multiple(const pulse_trig_t *trigger, double second_thresh) {
	
	// Check that trigger & trigger->edge are not NULL
	if (trigger == NULL || trigger->edge == NULL) {
		return NULL;
	}
	
	// Check that trigger->threshold & second_thresh are not NAN
	if (trigger->threshold == NAN || second_thresh == NAN) {
		return NULL;
	}
	
	// Allocate a new point list to hold the found peak(s)
	pulse_peak_list_t *list = pulse_peak_list_create();
	
	// Beginning at trigger->edge, search for peaks within the associated data
	point_list_p *position = trigger->edge;
	point_list_p *max = trigger->edge;
	do {
		double yval = point_get_y(point_list_get_point(position));
		
		// Ensure that the current y-value is greater than the threshold, break out of the loop otherwise
		if (yval < trigger->threshold) {
			break;
		}
		
		// Check if yval is greater than the y-value of max, update max if so; if not, check if yval is less than the difference between the y-value of max and second_thresh
		if (yval > point_get_y(point_list_get_point(max))) {
			max = position;
		} else if (yval < (point_get_y(point_list_get_point(max)) - second_thresh)) {
			// The current value of max should be stored as a new peak in list
			pulse_peak_t *peak = pulse_peak_create(trigger->edge, max, position);
			pulse_peak_list_ins_next(list, pulse_peak_list_last(list), peak);
		}
		
		/***************************************/
		/***** THIS FUNCTION IS INCOMPLETE *****/
		/***************************************/
		
	} while ((position = point_list_next(position)));
	
	
	return list;
}



static double hplctrad_average_bunch(point_list_p *start, point_list_p **end, size_t size) {
	
	// Check that start and end are not NULL and that size is not zero 
	if (start == NULL || end == NULL || size == 0) {
		return NAN;
	}
	
	// If size is less than 2, return the y-value of the point at start
	if (size < 2) {
		return point_list_get_point_y(start);
	}
	
	// Compute the average of the bunch
	double sum = 0;
	size_t n = 0;
	
	do {
		if (n == size) {
			break;
		}
		sum += point_list_get_point_y(start);
		*end = start;
		n++;
	} while ((start = point_list_next(start)));
	
	return sum / n;
}

static double hplctrad_slope_bunch_interval(point_list_p *start, point_list_p **end, size_t bunchsize, size_t intervals) {
	
	// Check that start & end are not NULL and that bunchsize & intervals are not zero
	if (start == NULL || end == NULL || bunchsize == 0 || intervals == 0) {
		return NAN;
	}
	
	// Compute the average of the initial bunch
	point_list_p *prev_bunch_start = start;
	double prev_bunch_avg = hplctrad_average_bunch(start, &start, bunchsize);
	
	// Check that start is still not NULL, then increment it and check again
	if (start == NULL) {
		return NAN;
	}
	if ((start = point_list_next(start)) == NULL) {
		return NAN;
	}
	
	// Step through the remaining bunches to calculate & sum the slope of each bunch interval
	double slope_sum = 0;
	size_t n = 0;
	do {
		double deltax = point_list_get_point_x(start) - point_list_get_point_x(prev_bunch_start);
		prev_bunch_start = start;
		double curr_bunch_avg = hplctrad_average_bunch(start, &start, bunchsize);
		slope_sum += (curr_bunch_avg - prev_bunch_avg) / deltax;
		prev_bunch_avg = curr_bunch_avg;
		*end = start;
		n++;
		
		// Check to see if start is now NULL
		if (start == NULL) {
			break;
		}
		
	} while (n < intervals && (start = point_list_next(start)));
	
	
	
	return slope_sum / n;
}

static point_list_p *hplctrad_find_peak_takeoff(point_list_p *start, point_list_p **end, double takeoff_thresh, size_t bunchsize, size_t intervals) {
	
	// Check that start & end are not NULL and that takeoff_thresh is not NAN
	if (start == NULL || end == NULL || takeoff_thresh == NAN) {
		return NULL;
	}
	
	// Check that bunchsize & intervals are not zero
	if (bunchsize == 0 || intervals == 0) {
		return 0;
	}
	
	// Beginning at start, step through the associated data & search for a peak takeoff
	point_list_p *previous = start;
	point_list_p *takeoff = NULL;
	do {
		// Check if the slope calculated over the bunch interval(s) is greater than takeoff_thresh
		double slope = hplctrad_slope_bunch_interval(start, &start, bunchsize, intervals);
		if (slope == NAN) {
			// This means that only exactly one bunch (or less) was left in the data when the slope calculation was called for start; no further takeoff detection can be attempted and NULL should be returned
			return NULL;
		} else if (slope > takeoff_thresh) {
			// This means a takeoff was found
			takeoff = previous;
			break;
		}
		previous = *end = start;

	} while ((start = point_list_next(start)));
	
	return takeoff;
}

static point_list_p *hplctrad_find_peak_apex(point_list_p *start, point_list_p **end, size_t bunchsize, size_t intervals) {
	
	// Check that start & end are not NULL and that bunchsize & intervals are not zero
	if (start == NULL || end == NULL || bunchsize == 0 || intervals == 0) {
		return NULL;
	}
	
	// Beginning at start, step through the associated data & search for a peak apex
	point_list_p *previous = start;
	point_list_p *apex = NULL;
	do {
		// Check if the slope calculated over the bunch interval(s) is less than or equal to zero
		double slope = hplctrad_slope_bunch_interval(start, &start, bunchsize, intervals);
		if (slope == NAN) {
			// This means that only exactly one bunch (or less) was left in the data when the slope calculation was called for start; no further apex detection can be attempted and NULL should be returned
			return NULL;
		} else if (slope <= 0) {
			// This means an apex was found
			apex = previous;
			break;
		}
		previous = *end = start;
		
	} while ((start = point_list_next(start)));
	
	if (apex) {
		// If a takeoff was found, begin with previous and step through (bunchsize * intervals) points of data and find the highest value
		size_t n = 0;
		start = previous;
		do {
			if (n == bunchsize * intervals) {
				break;
			}
			double yval = point_list_get_point_y(start);
			// Check if yval is greater than the y-value of apex, update apex if so
			if (yval > point_list_get_point_y(apex)) {
				apex = start;
			}
			
		} while ((start = point_list_next(start)));
	}	
	
	return apex;
}

static point_list_p *hplctrad_find_peak_touchdown(point_list_p *start, point_list_p **end, double touchdown_thresh, size_t bunchsize, size_t intervals) {
	
	// Check that start & end are not NULL and that touchdown_thresh is not NAN
	if (start == NULL || end == NULL || touchdown_thresh == NAN) {
		return NULL;
	}
	
	// Check that bunchsize & intervals are not zero
	if (bunchsize == 0 || intervals == 0) {
		return NULL;
	}
	
	// Beginning at start, step through the associated data & search for a peak touchdown
	point_list_p *previous = start;
	point_list_p *touchdown = NULL;
	do {
		// Check if the inverse of the slope calculated over the bunch interval(s) is less than touchdown_thresh
		double slope = -1.0 * hplctrad_slope_bunch_interval(start, &start, bunchsize, intervals);
		if (slope == NAN) {
			// This means that only exactly one bunch (or less) was left in the data when the slope calculation was called for start; no further touchdown detection can be attepted and NULL should be returned
			return NULL;
		} else if (slope < touchdown_thresh) {
			// This means a touchdown was found
			touchdown = previous;
			break;
		}
		previous = *end = start;
		
	} while ((start = point_list_next(start)));
	
	return touchdown;
}

static pulse_peak_t *hplctrad_find_peak(point_list_p *start, point_list_p **end, double takeoff_thresh, double touchdown_thresh, size_t bunchsize, size_t intervals) {
	
	// Check that start & end are not NULL and that bunchsize & intervals are not zero
	if (start == NULL || end == NULL || bunchsize == 0 || intervals == 0) {
		return NULL;
	}
	
	// Check that the thresholds are not NAN
	if (takeoff_thresh == NAN || touchdown_thresh == NAN) {
		return NULL;
	}
	
	// Allocate storage for the new peak
	pulse_peak_t *peak = pulse_peak_create(NULL, NULL, NULL);
	if (peak == NULL) {
		return NULL;
	}
	
	// Search for peak takeoff
	point_list_p *takeoff = hplctrad_find_peak_takeoff(start, &start, takeoff_thresh, bunchsize, intervals);
	if (takeoff) {
		peak->takeoff = takeoff;
	} else {
		pulse_peak_decref(peak);
		return NULL;
	}
	
	// Search for peak apex
	point_list_p *apex = hplctrad_find_peak_apex(point_list_next(start), &start, bunchsize, intervals);
	if (apex) {
		peak->apex = apex;
	} else {
		pulse_peak_decref(peak);
		return NULL;
	}
	
	// Search for peak touchdown
	point_list_p *touchdown = hplctrad_find_peak_touchdown(point_list_next(start), &start, touchdown_thresh, bunchsize, intervals);
	if (touchdown) {
		peak->touchdown = touchdown;
	} else {
		pulse_peak_decref(peak);
		return NULL;
	}
	
	// Update end pointer
	*end = start;
	
	return peak;
}

pulse_peak_list_t *pulse_find_peaks_hplctrad(const point_list_t *data, double takeoff_thresh, double touchdown_thresh, size_t bunchsize, size_t intervals) {
	
	// Check that data is not NULL or of zero size
	if (data == NULL || point_list_size(data) == 0) {
		return NULL;
	}
	
	// Check that the thresholds are not NAN and that bunchsize and intervals are not zero
	if (takeoff_thresh == NAN || touchdown_thresh == NAN || bunchsize == NAN || intervals == NAN) {
		return NULL;
	}
	
	/*
	// Allocate a new peak list to hold the found peaks(s)
	pulse_peak_list_t *list = pulse_peak_list_create();
	*/
	
	// Calculate the bunching factor over which data points will be averaged and slope intervals will be calculated
	//size_t bunchsize = peakwidth / 15;
	
	// Step through data and search for peaks 
	
	/*
	point_list_p *position = point_list_first(data);
	point_list_p *previous = position;
	pulse_peak_t *peak = NULL;
	do {
		// Check if the slope calculated over the bunch interval(s) is greater than threshold
		double slope = hplctrad_slope_bunch_interval(position, &position, intervals);
		if (slope == NAN) {
			// This means that
		}
		if (slope != NAN && slope > threshold) {
			peak = pulse_peak_create(previous, NULL, NULL);
			break;
		}
		previous = position;
		
	} while ((position = point_list_next(position)));
	*/
	
	/*
	point_list_p *position = point_list_first(data);
	pulse_peak_t *peak = NULL;
	peak = hplctrad_find_peak(position, &position, takeoff_thresh, touchdown_thresh, bunchsize, intervals);
	if (peak) {
		pulse_peak_list_ins_next(list, pulse_peak_list_last(list), peak);
	}
	*/
	
	
	
	// Allocate a new peak list to hold the found peak(s)
	pulse_peak_list_t *peaks = pulse_peak_list_create();
	if (peaks == NULL) {
		return NULL;
	}
	
	// Step through data & search for peaks
	point_list_p *position = point_list_first(data);
	do {
		pulse_peak_t *peak = hplctrad_find_peak(position, &position, takeoff_thresh, touchdown_thresh, bunchsize, intervals);
		if (peak) {
			// Add the found peak to the the peaak list
			pulse_peak_list_ins_next(peaks, pulse_peak_list_last(peaks), peak);
		} else {
			break;
		}
		
	} while ((position = point_list_next(position)));
	
	
	return peaks;
}







