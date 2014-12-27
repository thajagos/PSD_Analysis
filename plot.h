#ifndef PLOT_H
#define PLOT_H

#include "data_real.h"
#include "pulse.h"

typedef struct point_list_plot_t point_list_plot_t;


point_list_plot_t *point_list_plot_create(point_list_t *data);

point_list_plot_t *point_list_plot_incref(point_list_plot_t *plot);

void point_list_plot_decref(point_list_plot_t *plot);

point_list_t *point_list_plot_get_data(point_list_plot_t *plot);

double point_list_plot_get_xmin(point_list_plot_t *plot);

double point_list_plot_get_xmax(point_list_plot_t *plot);

double point_list_plot_get_ymin(point_list_plot_t *plot);

double point_list_plot_get_ymax(point_list_plot_t *plot);

double point_list_plot_get_xmargin(point_list_plot_t *plot);

void point_list_plot_set_xmargin(point_list_plot_t *plot, double margin);

double point_list_plot_get_ymargin(point_list_plot_t *plot);

void point_list_plot_set_ymargin(point_list_plot_t *plot, double margin);

int point_list_plot_refresh(const point_list_plot_t *plot);

int point_list_plot_draw_hline(point_list_plot_t *plot, double yval);

int point_list_plot_draw_vline(point_list_plot_t *plot, double xval);

int point_list_plot_draw_crosshair(point_list_plot_t *plot, double xval, double yval, double size);


int point_list_plot_draw_pulse_peak(point_list_plot_t *plot, pulse_peak_t *peak, double size);



int point_list_plot_init();

int point_list_plot_setenv(const point_list_t *list);

int point_list_plot_point(const point_t *point);

int point_list_plot_all(const point_list_t *list);

int point_list_plot_end();

#endif
