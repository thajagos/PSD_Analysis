#include <math.h>
#include <plplot.h>

#include "plot.h"


static size_t point_list_plot_stream_count = 0;

struct point_list_plot_t {
	point_list_t *data;
	double xmin;
	double xmax;
	double ymin;
	double ymax;
	double xmargin;
	double ymargin;
	size_t stream_num;
	PLINT defcol;
	size_t ref_count;
};


static point_list_plot_t *point_list_plot_create0() {
	
	// Allocate storage for the new plot object
	point_list_plot_t *plot = malloc(sizeof(point_list_plot_t));
	if (plot == NULL) {
		return NULL;
	}
	
	// Initialize the object with default values
	plot->data = NULL;
	plot->xmin = NAN;
	plot->xmax = NAN;
	plot->ymin = NAN;
	plot->ymax = NAN;
	plot->xmargin = 0;
	plot->ymargin = 0;
	plot->defcol = 1;
	plot->ref_count = 1;
	
	// Initialize the plplot stream
	plot->stream_num = point_list_plot_stream_count++;
	plsstrm(plot->stream_num);
	plsdev("xwin");
	plinit();
	
	return plot;
}

point_list_plot_t *point_list_plot_create(point_list_t *data) {
	// If data is NULL, return a fully default plot object
	if (data == NULL) {
		return point_list_plot_create0();
	} else {
		// Check that data is not of zero size
		if (point_list_size(data) == 0) {
			return NULL;
		}
		
		// Allocate storage for the new plot object
		point_list_plot_t *plot = malloc(sizeof(point_list_plot_t));
		if (plot == NULL) {
			return NULL;
		}
		
		// Initialize the object members
		plot->data = point_list_incref(data);
		plot->xmin = point_list_find_x_min(data);
		plot->xmax = point_list_find_x_max(data);
		plot->ymin = point_list_find_y_min(data);
		plot->ymax = point_list_find_y_max(data);
		plot->xmargin = 0;
		plot->ymargin = 0;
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
}

point_list_plot_t *point_list_plot_incref(point_list_plot_t *plot) {
	plot->ref_count++;
	return plot;
}

void point_list_plot_decref(point_list_plot_t *plot) {
	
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

point_list_t *point_list_plot_get_data(point_list_plot_t *plot) {
	return plot->data;
}

double point_list_plot_get_xmin(point_list_plot_t *plot) {
	return plot->xmin;
}

double point_list_plot_get_xmax(point_list_plot_t *plot) {
	return plot->xmax;
}

double point_list_plot_get_ymin(point_list_plot_t *plot) {
	return plot->ymin;
}

double point_list_plot_get_ymax(point_list_plot_t *plot) {
	return plot->ymax;
}

double point_list_plot_get_xmargin(point_list_plot_t *plot) {
	return plot->xmargin;
}

void point_list_plot_set_xmargin(point_list_plot_t *plot, double margin) {
	
	// Save the value of margin
	plot->xmargin = margin;
	
	// Recalculate xmin & xmax
	double xsize = plot->xmax - plot->xmin;
	plot->xmin -= (xsize * margin);
	plot->xmax += (xsize * margin);
	
	// Reset the plot envelope
	plsstrm(plot->stream_num);
	plwind(plot->xmin, plot->xmax, plot->ymin, plot->ymax);
}

double point_list_plot_get_ymargin(point_list_plot_t *plot) {
	return plot->ymargin;
}

void point_list_plot_set_ymargin(point_list_plot_t *plot, double margin) {
	// Save the value of margin
	plot->ymargin = margin;
	
	// Recalculate ymin & ymax
	double ysize = plot->ymax - plot->ymin;
	plot->ymin -= (ysize * margin);
	plot->ymax += (ysize * margin);
	
	// Reset the plot envelope
	plsstrm(plot->stream_num);
	plwind(plot->xmin, plot->xmax, plot->ymin, plot->ymax);
}



int point_list_plot_refresh(const point_list_plot_t *plot) {
	
	plsstrm(plot->stream_num);
	
	double *x_array = point_list_x_array(plot->data);
	double *y_array = point_list_y_array(plot->data);
	
	plline(point_list_size(plot->data), x_array, y_array);
	
	// Cleanup
	free(x_array);
	free(y_array);
	
	return 0;
}

int point_list_plot_draw_hline(point_list_plot_t *plot, double yval) {
	
	plsstrm(plot->stream_num);
	plcol0(3);
	
	double x_array[2] = {plot->xmin, plot->xmax};
	double y_array[2] = {yval, yval};
	
	plline(2, x_array, y_array);
	
	plcol0(plot->defcol);
	
	return 0;
}

int point_list_plot_draw_vline(point_list_plot_t *plot, double xval) {
	
	plsstrm(plot->stream_num);
	plcol0(3);
	
	double x_array[2] = {xval, xval};
	double y_array[2] = {plot->ymin, plot->ymax};
	
	plline(2, x_array, y_array);
	
	plcol0(plot->defcol);
	
	return 0;
}

int point_list_plot_draw_crosshair(point_list_plot_t *plot, double xval, double yval, double size) {
	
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




int point_list_plot_draw_pulse_peak(point_list_plot_t *plot, pulse_peak_t *peak, double size) {
	
	plsstrm(plot->stream_num);
	plcol0(3);
	
	// Get peak positions
	point_list_p *takeoff = pulse_peak_get_takeoff(peak);
	point_list_p *apex = pulse_peak_get_apex(peak);
	point_list_p *touchdown = pulse_peak_get_touchdown(peak);
	
	// Draw baseline
	double bsln_xarray[2] = {point_list_get_point_x(takeoff), point_list_get_point_x(touchdown)};
	double bsln_yarray[2] = {point_list_get_point_y(takeoff), point_list_get_point_y(touchdown)};
	plline(2, bsln_xarray, bsln_yarray);
	
	// Draw apex crosshair
	point_list_plot_draw_crosshair(plot, point_list_get_point_x(apex), point_list_get_point_y(apex), size);
	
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



