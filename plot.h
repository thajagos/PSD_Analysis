#ifndef PLOT_H
#define PLOT_H

#include "data_real.h"


typedef struct point_list_plot_t {
	point_list_t * const data;
	const double xmin;
	const double xmax;
	const double ymin;
	const double ymax;
} point_list_plot_t;

point_list_plot_t *point_list_plot_create(point_list_t *data);

point_list_plot_t *point_list_plot_incref(point_list_plot_t *plot);

void point_list_plot_decref(point_list_plot_t *plot);

int point_list_plot_refresh(const point_list_plot_t *plot);

int point_list_plot_draw_hline(point_list_plot_t *plot, double yval);

int point_list_plot_draw_vline(point_list_plot_t *plot, double xval);

int point_list_plot_draw_crosshair(point_list_plot_t *plot, double xval, double yval, double size);



int point_list_plot_init();

int point_list_plot_setenv(const point_list_t *list);

int point_list_plot_point(const point_t *point);

int point_list_plot_all(const point_list_t *list);

int point_list_plot_end();

#endif
