#ifndef DATA_REAL_H
#define DATA_REAL_H

#include <math.h>
#include <stdbool.h>

#include "data_abstract.h"


/***** Point Object Declarations *****/

typedef struct point_t {
    double x;
    double y;
    unsigned int ref_count;
} point_t;

point_t *point_create(double x, double y);

point_t *point_incref(point_t *point);

void point_decref(point_t *point);

point_t *point_copy(const point_t *point);

#define point_get_x(point) ( (point)->x )

#define point_get_y(point) ( (point)->y )

#define point_set_x(point, value) ( (point)->x = (value) )

#define point_set_y(point, value) ( (point)->y = (value) )


/***** Point List Object Declarations *****/

// The sorted flags in point_list_t are equal to 1 if the list is sorted in ascending order, -1 if sorted in descending order, or zero if the list is unsorted; these flags are automatically reset by functions that manipulate the point list unless the operation is guaranteed not to change the ordered status of the list

typedef struct point_list_t {
    llist_t *points;
    int x_sorted;
    int y_sorted;
    bool x_unique;
    bool y_unique;
    unsigned int ref_count;
} point_list_t;

//typedef void *point_list_p;

typedef struct point_list_p point_list_p;

point_list_t *point_list_create();

point_list_t *point_list_incref(point_list_t *list);

void point_list_decref(point_list_t *list);

void point_list_decref_void(void *list);

point_list_t *point_list_copy(const point_list_t *list);

size_t point_list_size(const point_list_t *list);

point_list_p *point_list_first(const point_list_t *list);

point_list_p *point_list_next(const point_list_p *pp);

point_list_p *point_list_last(const point_list_t *list);

int point_list_ins_next(point_list_t *list, point_list_p *pp, point_t *point);

int point_list_rem_next(point_list_t *list, point_list_p *pp, point_t **point);

int point_list_del_next(point_list_t *list, point_list_p *pp);

point_t *point_list_get_point(const point_list_p *pp);

double point_list_get_point_x(const point_list_p *pp);

double point_list_get_point_y(const point_list_p *pp);

int point_list_get_index_of_position(point_list_t *list, point_list_p *search);

double *point_list_x_array(const point_list_t *list);

double *point_list_y_array(const point_list_t *list);

#define point_list_get_x_sorted(list) ( (list)->x_sorted )

#define point_list_get_y_sorted(list) ( (list)->y_sorted )

// The verify sorting functions return 1 if the list is sorted in the prescribed order, 0 if not sorted, or -1 on error; if the list is found to be sorted, the corresponding sorted flag value will be set (the other flag will be left untouched)

int point_list_verify_x_ascending(point_list_t *list);

int point_list_verify_x_descending(point_list_t *list);

int point_list_verify_y_ascending(point_list_t *list);

int point_list_verify_y_descending(point_list_t *list);

// The sorting functions return 0 on success or -1 on error

int point_list_sort_x_ascending(point_list_t *list);

int point_list_sort_x_descending(point_list_t *list);

int point_list_sort_y_ascending(point_list_t *list);

int point_list_sort_y_descending(point_list_t *list);

#define point_list_get_x_unique(list) ( (list)->x_unique )

#define point_list_get_y_unique(list) ( (list)->y_unique )

// The verify unique functions return 1 if every point in the list has only one instance of the prescribed value, 0 if multiple instances exist, and -1 on error

int point_list_verify_x_unique(point_list_t *list);

int point_list_verify_y_unique(point_list_t *list);

double point_list_find_x_min(const point_list_t *list);

double point_list_find_x_max(const point_list_t *list);

double point_list_find_y_min(const point_list_t *list);

double point_list_find_y_max(const point_list_t *list);

#endif
