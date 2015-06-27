#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "data_real.h"

/***** Point Object Implementation *****/

point_t *point_create(double x, double y) {
    // Allocate storage for the new point object
    point_t *point = malloc(sizeof(point_t));
    if (point == NULL) {
        return NULL;
    }
    
    // Initialize the object with specified/default values
    point->x = x;
    point->y = y;
    point->ref_count = 1;

    return point;
}

point_t *point_incref(point_t *point) {
    point->ref_count++;
    return point;
}

void point_decref(point_t *point) {
    assert(point->ref_count > 0);
    if (--point->ref_count == 0) {
        free(point);
    }
}

point_t *point_copy(const point_t *point) {
    // Check that point is not NULL
    if (point == NULL) {
        return NULL;
    }
    
    point_t *newpoint = point_create(point_get_x(point), point_get_y(point));
    if (newpoint == NULL) {
        return NULL;
    }
    
    return newpoint;
}


/***** Point List Object Implementation *****/

point_list_t *point_list_create() {
    // Allocate storage for the new point list object
    point_list_t *list = malloc(sizeof(point_list_t));
    if (list == NULL) {
        return NULL;
    }
    
    // Initialize the object with default values
    list->x_sorted = 0;
    list->y_sorted = 0;
    list->x_unique = false;
    list->y_unique = false;
    list->ref_count = 1;
    
    // Create llist_t object for points, if unsuccessful free list and return NULL
    if ((list->points = llist_create( (void (*)(void *)) point_decref)) == NULL) {
        free(list);
        return NULL;
    }
    
    return list;
}

point_list_t *point_list_incref(point_list_t *list) {
    list->ref_count++;
    return list;
}

void point_list_decref(point_list_t *list) {
    assert(list->ref_count > 0);
    if (--list->ref_count == 0) {
        llist_decref(list->points);
        free(list);
    }
}

void point_list_decref_void(void *list) {
	point_list_decref((point_list_t *) list);
}

point_list_t *point_list_copy(const point_list_t *list) {
    
    // Create new point list object
    point_list_t *newlist = point_list_create();
    if (newlist == NULL) {
        return NULL;
    }
    
    // Copy the status flags
    newlist->x_sorted = list->x_sorted;
    newlist->y_sorted = list->y_sorted;
    newlist->x_unique = list->x_unique;
    newlist->y_unique = list->y_unique;
    
    // Walk through point list and copy each new value
    point_list_p *old_pos = point_list_first(list);
    point_list_p *new_pos = NULL;
    
    while (old_pos != NULL) {
        // Copy the point object found at the original position
        point_t *old_pos_pt = point_list_get_point(old_pos);
        point_t *new_pos_pt = point_create(point_get_x(old_pos_pt), point_get_y(old_pos_pt));
        
        // Insert the new point object into the new point list
        point_list_ins_next(newlist, new_pos, new_pos_pt);
        
        // Update the position pointers
        old_pos = point_list_next(old_pos);
        if (new_pos == NULL) {
            // This is the case when the new list is still empty
            new_pos = point_list_first(newlist);
        } else {
            new_pos = point_list_next(new_pos);
        }
    }
    
    return newlist;
}

size_t point_list_size(const point_list_t *list) {
    return llist_size(list->points);
}

point_list_p *point_list_first(const point_list_t *list) {
    return (point_list_p *) llist_head(list->points);
}

point_list_p *point_list_next(const point_list_p *pp) {
    return (point_list_p *) llist_next( (llist_element_t *) pp);
}

point_list_p *point_list_last(const point_list_t *list) {
    return (point_list_p *) llist_tail(list->points);
}

int point_list_ins_next(point_list_t *list, point_list_p *pp, point_t *point) {
    // Reset the flags
    list->x_sorted = 0;
    list->y_sorted = 0;
    list->x_unique = false;
    list->y_unique = false;
    
    llist_element_t *element = (llist_element_t *) pp;
    return llist_ins_next(list->points, element, point);
}

int point_list_rem_next(point_list_t *list, point_list_p *pp, point_t **point) {
    llist_element_t *element = (llist_element_t *) pp;
    return llist_rem_next(list->points, element, (void **) point);
}

int point_list_del_next(point_list_t *list, point_list_p *pp) {
    llist_element_t *element = (llist_element_t *) pp;
    return llist_del_next(list->points, element);
}

point_t *point_list_get_point(const point_list_p *pp) {
    llist_element_t *element = (llist_element_t *) pp;
    return (point_t *) llist_data(element);
}

double point_list_get_point_x(const point_list_p *pp) {
	llist_element_t *element = (llist_element_t *) pp;
	return ((point_t *) llist_data(element))->x;
}

double point_list_get_point_y(const point_list_p *pp) {
	llist_element_t *element = (llist_element_t *) pp;
	return ((point_t *) llist_data(element))->y;
}

int point_list_get_index_of_position(point_list_t *list, point_list_p *search) {
	
	// Check that list and search are not NULL
	if (list == NULL || search == NULL) {
		return -1;
	}
	
	// Check that the first entry is not search
	int index = 0;
	point_list_p *position = point_list_first(list);
	if (position == search) {
		return index;
	}
	
	// Step through the list to find search
	while ((position = point_list_next(position)) != search) {
		
		// Check if the endo of the list was reached before search was found
		if (position == NULL) {
			return -1;
		}
		
		index++;
	}
	
	return index;
}

double *point_list_x_array(const point_list_t *list) {
    unsigned int listsize = point_list_size(list);
    
    // Allocate space for double array
    double *array = malloc(sizeof(double) * listsize);
    if (array == NULL) {
        return NULL;
    }
    
    point_list_p *position = point_list_first(list);
    unsigned int count = 0;
    
    do {
        *(array + count) = (point_list_get_point(position))->x;
        count++;
    } while ((position = point_list_next(position)));
    
    return array;
}

double *point_list_y_array(const point_list_t *list) {
    unsigned int listsize = point_list_size(list);
    
    // Allocate space for double array
    double *array = malloc(sizeof(double) * listsize);
    if (array == NULL) {
        return NULL;
    }
    
    point_list_p *position = point_list_first(list);
    unsigned int count = 0;
    
    do {
        *(array + count) = (point_list_get_point(position))->y;
        count++;
    } while ((position = point_list_next(position)));
    
    return array;
}

int point_list_verify_x_ascending(point_list_t *list) {
    // Check that list is not NULL
    if (list == NULL) {
        return -1;
    }
    
    point_list_p *position = point_list_first(list);
    point_list_p *previous = NULL;
    
    int result = 1;
    
    do {
        // Check if this is the first time entering the loop
        if (previous == NULL) {
            previous = position;
            continue;
        }
        
        // Check if the current x value is less than the previous value, if so, change result value and break out of the loop
        point_t *pos_pt = point_list_get_point(position);
        point_t *prev_pt = point_list_get_point(previous);
        if (pos_pt->x < prev_pt->x) {
            result = 0;
            break;
        }
        
        previous = position;
    } while ((position = point_list_next(position)));
    
    // If result is equal to 1, set the x_sorted flag in list
    if (result == 1) {
        list->x_sorted = 1;
    }
    
    return result;
}

int point_list_verify_x_descending(point_list_t *list) {
    // Check that list is not NULL
    if (list == NULL) {
        return -1;
    }
    
    point_list_p *position = point_list_first(list);
    point_list_p *previous = NULL;
    
    int result = 1;
    
    do {
        // Check if this is the first time entering the loop
        if (previous == NULL) {
            previous = position;
            continue;
        }
        
        // Check if the current x value is greater than the previous value, if so, change result value and break out of the loop
        point_t *pos_pt = point_list_get_point(position);
        point_t *prev_pt = point_list_get_point(previous);
        if (pos_pt->x > prev_pt->x) {
            result = 0;
            break;
        }
        
        previous = position;
    } while ((position = point_list_next(position)));
    
    // If result is equal to 1, set the x_sorted flag in list
    if (result == 1) {
        list->x_sorted = -1;
    }
    
    return result;
}

int point_list_verify_y_ascending(point_list_t *list) {
    // Check that list is not NULL
    if (list == NULL) {
        return -1;
    }
    
    point_list_p *position = point_list_first(list);
    point_list_p *previous = NULL;
    
    int result = 1;
    
    do {
        // Check if this is the first time entering the loop
        if (previous == NULL) {
            previous = position;
            continue;
        }
        
        // Check if the current y value is less than the previous value, if so, change result value and break out of the loop
        point_t *pos_pt = point_list_get_point(position);
        point_t *prev_pt = point_list_get_point(previous);
        if (pos_pt->y < prev_pt->y) {
            result = 0;
            break;
        }
        
        previous = position;
    } while ((position = point_list_next(position)));
    
    // If result is equal to 1, set the y_sorted flag in list
    if (result == 1) {
        list->y_sorted = 1;
    }
    
    return result;
}

int point_list_verify_y_descending(point_list_t *list) {
    // Check that list is not NULL
    if (list == NULL) {
        return -1;
    }
    
    point_list_p *position = point_list_first(list);
    point_list_p *previous = NULL;
    
    int result = 1;
    
    do {
        // Check if this is the first time entering the loop
        if (previous == NULL) {
            previous = position;
            continue;
        }
        
        // Check if the current y value is greater than the previous value, if so, change result value and break out of the loop
        point_t *pos_pt = point_list_get_point(position);
        point_t *prev_pt = point_list_get_point(previous);
        if (pos_pt->y > prev_pt->y) {
            result = 0;
            break;
        }
        
        previous = position;
    } while ((position = point_list_next(position)));
    
    // If result is equal to 1, set the y_sorted flag in list
    if (result == 1) {
        list->y_sorted = -1;
    }
    
    return result;
}

static int point_list_compare_x_ascending(const void *point1, const void *point2) {
    
    // Check to see if both point1 & point2 are NULL; if only one is NULL, return the proper value according to the llist_mergesort() interface
    if (point1 == NULL && point2 == NULL) {
        return 0;
    } else if (point1 == NULL) {
        return 1;
    } else if (point2 == NULL) {
        return -1;
    }
    
    // Since neither point1 or point2 are NULL, compare their x-values
    double x1 = point_get_x((point_t *) point1);
    double x2 = point_get_x((point_t *) point2);
    
    if (x1 > x2) {
        return 1;
    } else if (x1 < x2) {
        return -1;
    } else {
        return 0;
    }
}

int point_list_sort_x_ascending(point_list_t *list) {
    
    // Sort the list
    int result = llist_mergesort(list->points, point_list_compare_x_ascending);
    
    // If the sort was successful, set the x_sorted flag in list
    if (result == 0) {
        list->x_sorted = 1;
    }
    
    return result;
}

static int point_list_compare_x_descending(const void *point1, const void *point2) {
    
    // Check to see if both point1 & point2 are NULL; if only one is NULL, return the proper value according to the llist_mergesort() interface
    if (point1 == NULL && point2 == NULL) {
        return 0;
    } else if (point1 == NULL) {
        return 1;
    } else if (point2 == NULL) {
        return -1;
    }
    
    // Since neither point1 or point2 are NULL, compare their x-values
    double x1 = point_get_x((point_t *) point1);
    double x2 = point_get_x((point_t *) point2);
    
    if (x1 < x2) {
        return 1;
    } else if (x1 > x2) {
        return -1;
    } else {
        return 0;
    }
}

int point_list_sort_x_descending(point_list_t *list) {
    
    // Sort the list
    int result = llist_mergesort(list->points, point_list_compare_x_descending);
    
    // If the sort was successful, set the x_sorted flag in list
    if (result == 0) {
        list->x_sorted = -1;
    }
    
    return result;
}

static int point_list_compare_y_ascending(const void *point1, const void *point2) {
    
    // Check to see if both point1 & point2 are NULL; if only one is NULL, return the proper value according to the llist_mergesort() interface
    if (point1 == NULL && point2 == NULL) {
        return 0;
    } else if (point1 == NULL) {
        return 1;
    } else if (point2 == NULL) {
        return -1;
    }
    
    // Since neither point1 or point2 are NULL, compare their y-values
    double y1 = point_get_y((point_t *) point1);
    double y2 = point_get_y((point_t *) point2);
    
    if (y1 > y2) {
        return 1;
    } else if (y1 < y2) {
        return -1;
    } else {
        return 0;
    }
}

int point_list_sort_y_ascending(point_list_t *list) {
    
    // Sort the list
    int result = llist_mergesort(list->points, point_list_compare_y_ascending);
    
    // If the sort was successful, set the y_sorted flag in list
    if (result == 0) {
        list->y_sorted = 1;
    }
    
    return result;
}

static int point_list_compare_y_descending(const void *point1, const void *point2) {
    
    // Check to see if both point1 & point2 are NULL; if only one is NULL, return the proper value according to the llist_mergesort() interface
    if (point1 == NULL && point2 == NULL) {
        return 0;
    } else if (point1 == NULL) {
        return 1;
    } else if (point2 == NULL) {
        return -1;
    }
    
    // Since neither point1 or point2 are NULL, compare their y-values
    double y1 = point_get_y((point_t *) point1);
    double y2 = point_get_y((point_t *) point2);
    
    if (y1 < y2) {
        return 1;
    } else if (y1 > y2) {
        return -1;
    } else {
        return 0;
    }
}

int point_list_sort_y_descending(point_list_t *list) {
    
    // Sort the list
    int result = llist_mergesort(list->points, point_list_compare_y_descending);
    
    // If the sort was successful, set the y_sorted flag in list
    if (result == 0) {
        list->y_sorted = -1;
    }
    
    return result;
}

int point_list_verify_x_unique(point_list_t *list) {
    // Check that list is not NULL
    if (list == NULL) {
        return -1;
    }
    
    point_list_t *sorted_list = NULL;
    
    // Check to see if list is sorted in x, otherwise create a copy of list and sort it
    if (list->x_sorted != 0) {
        point_list_incref(list);
        sorted_list = list;
    } else {
        sorted_list = point_list_copy(list);
        if (sorted_list == NULL) {
            return -1;
        }
        
        if (point_list_sort_x_ascending(sorted_list) == -1) {
            point_list_decref(sorted_list);
            return -1;
        }
    }
    
    // Step through the sorted list and check that each x-value is not equal to the previous value
    point_list_p *position = point_list_first(list);
    point_list_p *previous = NULL;
    
    int result = 1;
    
    do {
        // Check if this is the first time entering the loop
        if (previous == NULL) {
            previous = position;
            continue;
        }
        
        // Check if the current x-value is equal to the previous value, if so, change result value and break out of the loop
        point_t *pos_pt = point_list_get_point(position);
        point_t *prev_pt = point_list_get_point(previous);
        if (pos_pt->x == prev_pt->x) {
            result = 0;
            break;
        }
        
        previous = position;
    } while ((position = point_list_next(position)));
    
    // If result is equal to 1, set the x_unique flag in list
    if (result == 1) {
        list->x_unique = true;
    }
    
    // Cleanup
    point_list_decref(sorted_list);
    
    return result;
}

int point_list_verify_y_unique(point_list_t *list) {
    // Check that list is not NULL
    if (list == NULL) {
        return -1;
    }
    
    point_list_t *sorted_list = NULL;
    
    // Check to see if list is sorted in y, otherwise create a copy of list and sort it
    if (list->y_sorted != 0) {
        point_list_incref(list);
        sorted_list = list;
    } else {
        sorted_list = point_list_copy(list);
        if (sorted_list == NULL) {
            return -1;
        }
        
        if (point_list_sort_y_ascending(sorted_list) == -1) {
            point_list_decref(sorted_list);
            return -1;
        }
    }
    
    // Step through the sorted list and check that each y-value is not equal to the previous value
    point_list_p *position = point_list_first(list);
    point_list_p *previous = NULL;
    
    int result = 1;
    
    do {
        // Check if this is the first time entering the loop
        if (previous == NULL) {
            previous = position;
            continue;
        }
        
        // Check if the current y-value is equal to the previous value, if so, change result value and break out of the loop
        point_t *pos_pt = point_list_get_point(position);
        point_t *prev_pt = point_list_get_point(previous);
        if (pos_pt->y == prev_pt->y) {
            result = 0;
            break;
        }
        
        previous = position;
    } while ((position = point_list_next(position)));
    
    // If result is equal to 1, set the y_unique flag in list
    if (result == 1) {
        list->y_unique = true;
    }
    
    // Cleanup
    point_list_decref(sorted_list);
    
    return result;
}

double point_list_find_x_min(const point_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return NAN;
	}
	
	// If list is x-sorted, pull the min value from the head or tail of the list; otherwise, step through the list to find the minimum value
	if (list->x_sorted == 1) {
		return point_get_x(point_list_get_point(point_list_first(list)));
	} else if (list->x_sorted == -1) {
		return point_get_x(point_list_get_point(point_list_last(list)));
	} else {
		
		point_list_p *position = point_list_first(list);
		double min = point_get_x(point_list_get_point(position));
		
		if ((position = point_list_next(position))) {
			do {
				min = fmin(min, point_get_x(point_list_get_point(position)));
				
			} while ((position = point_list_next(position)));
		} else {
			return NAN;
		}
		
		return min;
	}
}

double point_list_find_x_max(const point_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return NAN;
	}
	
	// If list is x-sorted, pull the max value from the head or tail of the list; otherwise, step through the list to find the maximum value
	if (list->x_sorted == 1) {
		return point_get_x(point_list_get_point(point_list_last(list)));
	} else if (list->x_sorted == -1) {
		return point_get_x(point_list_get_point(point_list_first(list)));
	} else {
		
		point_list_p *position = point_list_first(list);
		double max = point_get_x(point_list_get_point(position));
		
		if ((position = point_list_next(position))) {
			do {
				max = fmax(max, point_get_x(point_list_get_point(position)));
				
			} while ((position = point_list_next(position)));
		} else {
			return NAN;
		}
		
		return max;
	}
	
}

double point_list_find_y_min(const point_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return NAN;
	}
	
	// If list is y-sorted, pull the min value from the head or tail of the list; otherwise, step through the list to find the minimum value
	if (list->y_sorted == 1) {
		return point_get_y(point_list_get_point(point_list_first(list)));
	} else if (list->y_sorted == -1) {
		return point_get_y(point_list_get_point(point_list_last(list)));
	} else {
		
		point_list_p *position = point_list_first(list);
		double min = point_get_y(point_list_get_point(position));
		
		if ((position = point_list_next(position))) {
			do {
				min = fmin(min, point_get_y(point_list_get_point(position)));
				
			} while ((position = point_list_next(position)));
		} else {
			return NAN;
		}
		
		return min;
	}
}

double point_list_find_y_max(const point_list_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return NAN;
	}
	
	// If list is y-sorted, pull the max value from the head or tail of the list; otherwise, step through the list to find the minimum value
	if (list->y_sorted == 1) {
		return point_get_y(point_list_get_point(point_list_last(list)));
	} else if (list->y_sorted == -1) {
		return point_get_y(point_list_get_point(point_list_first(list)));
	} else {
		
		point_list_p *position = point_list_first(list);
		double max = point_get_y(point_list_get_point(position));
		
		if ((position = point_list_next(position))) {
			do {
				max = fmax(max, point_get_y(point_list_get_point(position)));
				
			} while ((position = point_list_next(position)));
		} else {
			return NAN;
		}
		
		return max;
	}
}





