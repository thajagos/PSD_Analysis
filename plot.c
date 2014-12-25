#include <math.h>
#include <plplot.h>

#include "plot.h"




static size_t point_list_plot_stream_count = 0;

typedef struct point_list_plot_t_ {
	// Public members
	point_list_t *data;
	double xmin;
	double xmax;
	double ymin;
	double ymax;
	
	// Private members
	size_t stream_num;
	PLINT defcol;
	size_t ref_count;
	
} point_list_plot_t_;

static point_list_plot_t_ *point_list_plot_ctor0() {
	
	// Allocate storage for the new plot object
	point_list_plot_t_ *plot = malloc(sizeof(point_list_plot_t_ *));
	if (plot == NULL) {
		return NULL;
	}
	
	// Initialize the object with default values
	plot->data = NULL;
	plot->xmin = NAN;
	plot->xmax = NAN;
	plot->ymin = NAN;
	plot->ymax = NAN;
	plot->defcol = 1;
	plot->ref_count = 1;
	
	// Initialize the plplot stream
	plot->stream_num = point_list_plot_stream_count++;
	plsstrm(plot->stream_num);
	plsdev("xwin");
	plinit();
	
	return plot;
}

static point_list_plot_t_ *point_list_plot_ctor(point_list_t *data) {
	
	// Check that data is not NUll or of zero size
	if (data == NULL || point_list_size(data) == 0) {
		return NULL;
	}
	
	// Allocate storage for the new plot object
	point_list_plot_t_ *plot = malloc(sizeof(point_list_plot_t_));
	if (plot == NULL) {
		return NULL;
	}
	
	// Initialize the object members
	plot->data = point_list_incref(data);
	plot->xmin = point_list_find_x_min(data);
	plot->xmax = point_list_find_x_max(data);
	plot->ymin = point_list_find_y_min(data);
	plot->ymax = point_list_find_y_max(data);
	plot->defcol = 1;
	plot->ref_count = 1;
	
	// Initialize the plplot stream & set the window envelope
	plot->stream_num = point_list_plot_stream_count++;
	plsstrm(plot->stream_num);
	plsdev("xwin");
	plinit();
	plenv(plot->xmin, plot->xmax, plot->ymin, plot->ymax, 0, 0);
	
	return plot;
}

point_list_plot_t *point_list_plot_create(point_list_t *data) {
	
	if (data == NULL) {
		return (point_list_plot_t *) point_list_plot_ctor0();
	} else {
		return (point_list_plot_t *) point_list_plot_ctor(data);
	}
}

point_list_plot_t *point_list_plot_incref(point_list_plot_t *plot_) {
	
	point_list_plot_t_ *plot = (point_list_plot_t_ *) plot_;
	plot->ref_count++;
	
	return plot_;
}

static void point_list_plot_dtor(point_list_plot_t_ *plot) {
	
	if (--plot->ref_count == 0) {
		if (plot->data) {
			point_list_decref(plot->data);
		}
		plsstrm(plot->stream_num);
		plend1();
		point_list_plot_stream_count--;
		free(plot);
	}
}

void point_list_plot_decref(point_list_plot_t *plot_) {
	
	point_list_plot_t_ *plot = (point_list_plot_t_ *) plot_;
	point_list_plot_dtor(plot);
	
}

int point_list_plot_refresh(const point_list_plot_t *plot_) {
	
	point_list_plot_t_ *plot = (point_list_plot_t_ *) plot_;
	plsstrm(plot->stream_num);
	
	double *x_array = point_list_x_array(plot->data);
	double *y_array = point_list_y_array(plot->data);
	
	plline(point_list_size(plot->data), x_array, y_array);
	
	// Cleanup
	free(x_array);
	free(y_array);
	
	return 0;
}

int point_list_plot_draw_hline(point_list_plot_t *plot_, double yval) {
	
	point_list_plot_t_ *plot = (point_list_plot_t_ *) plot_;
	plsstrm(plot->stream_num);
	plcol0(3);
	
	double x_array[2] = {plot->xmin, plot->xmax};
	double y_array[2] = {yval, yval};
	
	plline(2, x_array, y_array);
	
	plcol0(plot->defcol);
	
	return 0;
}

int point_list_plot_draw_vline(point_list_plot_t *plot_, double xval) {
	
	point_list_plot_t_ *plot = (point_list_plot_t_ *) plot_;
	plsstrm(plot->stream_num);
	plcol0(3);
	
	double x_array[2] = {xval, xval};
	double y_array[2] = {plot->ymin, plot->ymax};
	
	plline(2, x_array, y_array);
	
	plcol0(plot->defcol);
	
	return 0;
}

int point_list_plot_draw_crosshair(point_list_plot_t *plot_, double xval, double yval, double size) {
	
	point_list_plot_t_ *plot = (point_list_plot_t_ *) plot_;
	plsstrm(plot->stream_num);
	plcol0(3);
	
	double xhalf = (plot->xmax - plot->xmin) * size / 2;
	double yhalf = (plot->ymax - plot->ymin) * size / 2;
	
	double x_array[4] = {xval - xhalf, xval + xhalf, xval, xval};
	double y_array[4] = {yval, yval, yval - yhalf, yval + yhalf};
	
	plline(2, x_array, y_array);
	plline(2, x_array + 2, y_array + 2);
	
	plcol0(plot->defcol);
	
	return 0;
}







int point_list_plot_init() {
	
	plsdev("xwin");
	plinit();
	
	return 0;
}

int point_list_plot_setenv(const point_list_t *list) {
	
	double xmin = point_list_find_x_min(list);
	double xmax = point_list_find_x_max(list);
	double ymin = point_list_find_y_min(list);
	double ymax = point_list_find_y_max(list);
	
	plenv(xmin, xmax, ymin, ymax, 0, 0);
	
	return 0;
}

int point_list_plot_point(const point_t *point) {
	
	plpoin(1, &point_get_x(point), &point_get_y(point), 0);
	
	return 0;
}

int point_list_plot_all(const point_list_t *list) {
	
	double *x_array = point_list_x_array(list);
	double *y_array = point_list_y_array(list);
	
	plline(point_list_size(list), x_array, y_array);
	
	// Cleanup
	free(x_array);
	free(y_array);
	
	return 0;
}

int point_list_plot_end() {
	
	plend();
	
	return 0;
}



