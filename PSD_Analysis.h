#ifndef PSD_ANALYSIS_H
#define PSD_ANALYSIS_H

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>

#include "csv_file.h"
#include "data_real.h"
#include "filemanager.h"
#include "parameters.h"

struct psd_datarange_t {
	double xor;
	double xinc;
	double yor;
	double yinc;
	bool ext_range;
	long int wpos;
};

point_t *csv_line_to_point(const csv_file_line_t *line);

point_list_t *csv_file_to_point_list(const csv_file_t *csv_file);

csv_file_t *point_list_to_csv(const point_list_t *list);

point_list_t *load_csv_to_point_list(const char *path, const char *delimiter);

point_list_t *load_badpulse_csv_to_point_list(const char *path, const char *delimiter);

point_list_t *read_hex_to_point_list(FILE* hexdata, struct psd_datarange_t range);

struct psd_datarange_t psd_datarange_json_build_via_param_list(param_list_tm_t *tm, fm_manager_t *fm, const char *path, param_list_t **list, int *err);

/***** New Data & Settings Processing Function Declarations *****/

int define_json_param_types(param_list_tm_t *tm);

double convert_voltage_unit_string_to_double(const char *unit_s);

double convert_time_unit_string_to_double(const char *unit_s);

double convert_range_string_to_double(const char *range_s);

int convert_resolution_string_to_adc_max(const char *resolution_s, int16_t *adc_max);

/***** Data Bundle Object Declarations *****/

typedef struct psd_databundle_t psd_databundle_t;

psd_databundle_t *psd_databundle_create(FILE *stream);

psd_databundle_t *psd_databundle_incref(psd_databundle_t *bundle);

void psd_databundle_decref(psd_databundle_t *bundle);

size_t psd_databundle_size(psd_databundle_t *bundle);

const char *psd_databundle_get_hexdata(psd_databundle_t *bundle, size_t index);

int psd_databundle_print(const psd_databundle_t *bundle, FILE *stream);

point_list_t *psd_databundle_convert_hexdata_to_point_list(psd_databundle_t *bundle, size_t index, const char *delim, double range, double analog_offset, int16_t adc_max, double t_unit, double v_unit);




/***** Pulse Filter Type Object Declarations *****/

typedef struct psd_filter_type_t psd_filter_type_t;

typedef int (*psd_filter_method_f)(param_list_t *params, point_list_t ***inputs, point_list_t **output, bool new);

psd_filter_type_t *psd_filter_type_create(const char *name, psd_filter_method_f method, param_list_type_t *param_type, size_t input_num);

psd_filter_type_t *psd_filter_type_incref(psd_filter_type_t *type);

void psd_filter_type_decref(psd_filter_type_t *type);

/***** Pulse Filter Type List Object Declarations *****/

typedef struct psd_filter_type_list_t psd_filter_type_list_t;

typedef struct psd_filter_type_list_p psd_filter_type_list_p;

psd_filter_type_list_t *psd_filter_type_list_create();

psd_filter_type_list_t *psd_filter_type_list_incref(psd_filter_type_list_t *list);

void psd_filter_type_list_decref(psd_filter_type_list_t *list);

size_t psd_filter_type_list_size(const psd_filter_type_list_t *list);

psd_filter_type_list_p *psd_filter_type_list_first(const psd_filter_type_list_t *list);

psd_filter_type_list_p *psd_filter_type_list_next(const psd_filter_type_list_p *position);

psd_filter_type_list_p *psd_filter_type_list_last(const psd_filter_type_list_t *list);

int psd_filter_type_list_ins_next(psd_filter_type_list_t *list, psd_filter_type_list_p *position, psd_filter_type_t *type);

int psd_filter_type_list_rem_next(psd_filter_type_list_t *list, psd_filter_type_list_p *position, psd_filter_type_t **type);

int psd_filter_type_list_del_next(psd_filter_type_list_t *list, psd_filter_type_list_p *position);

psd_filter_type_t *psd_filter_type_list_get_type(psd_filter_type_list_p *position);


/***** Pulse Filter Call Object Declarations *****/

typedef struct psd_filter_call_t psd_filter_call_t;

psd_filter_call_t *psd_filter_call_create(psd_filter_type_t *type, param_list_t *params);

psd_filter_call_t *psd_filter_call_incref(psd_filter_call_t *call);

void psd_filter_call_decref(psd_filter_call_t *call);

int psd_filter_call_print_with_padding(const psd_filter_call_t *call, FILE *stream, const char *pad);


/***** Pulse Filter Call List Object Declarations *****/

typedef struct psd_filter_call_list_t psd_filter_call_list_t;

typedef struct psd_filter_call_list_p psd_filter_call_list_p;

psd_filter_call_list_t *psd_filter_call_list_create();

psd_filter_call_list_t *psd_filter_call_list_incref(psd_filter_call_list_t *list);

void psd_filter_call_list_decref(psd_filter_call_list_t *list);

size_t psd_filter_call_list_size(const psd_filter_call_list_t *list);

psd_filter_call_list_p *psd_filter_call_list_first(const psd_filter_call_list_t *list);

psd_filter_call_list_p *psd_filter_call_list_next(const psd_filter_call_list_p *position);

psd_filter_call_list_p *psd_filter_call_list_last(const psd_filter_call_list_t *list);

int psd_filter_call_list_ins_next(psd_filter_call_list_t *list, psd_filter_call_list_p *position, psd_filter_call_t *call);

int psd_filter_call_list_rem_next(psd_filter_call_list_t *list, psd_filter_call_list_p *position, psd_filter_call_t **call);

int psd_filter_call_list_del_next(psd_filter_call_list_t *list, psd_filter_call_list_p *position);

psd_filter_call_t *psd_filter_call_list_get_call(const psd_filter_call_list_p *position);

psd_filter_call_t *psd_filter_call_list_get_call_for_index(const psd_filter_call_list_t *list, size_t index);

param_list_type_t *psd_filter_call_list_get_output_keys(const psd_filter_call_list_t *list);

point_list_t *psd_filter_call_list_exec(psd_filter_call_list_t *list, param_list_t **outputs);

int psd_filter_call_list_print_calls(const psd_filter_call_list_t *list, FILE *stream);


/***** Pulse Filter Type Manager Object Declarations *****/

typedef struct psd_filter_tm_t psd_filter_tm_t;

psd_filter_tm_t *psd_filter_tm_create();

psd_filter_tm_t *psd_filter_tm_incref(psd_filter_tm_t *tm);

void psd_filter_tm_decref(psd_filter_tm_t *tm);

param_list_tm_t *psd_filter_tm_get_param_tm(const psd_filter_tm_t *tm);

int psd_filter_tm_define_type(psd_filter_tm_t *tm, const char *name, psd_filter_method_f method, const char *param_typename, size_t input_num);

psd_filter_type_t *psd_filter_tm_search(psd_filter_tm_t *tm, const char *name);

psd_filter_call_list_t *psd_filter_tm_build_call_list(psd_filter_tm_t *tm, param_list_t *procedure, param_list_t *data_inputs);


/***** Pulse Trigger Type Object Declarations *****/

typedef struct psd_trigger_type_t psd_trigger_type_t;

typedef int (*psd_trigger_method_f)(param_list_t *params, point_list_t **data, point_list_p **begin, point_list_p **end);

psd_trigger_type_t *psd_trigger_type_create(const char *name, psd_trigger_method_f method, param_list_type_t *param_type, size_t data_num);

psd_trigger_type_t *psd_trigger_type_incref(psd_trigger_type_t *type);

void psd_trigger_type_decref(psd_trigger_type_t *type);


/***** Pulse Trigger Type List Object Declarations *****/

typedef struct psd_trigger_type_list_t psd_trigger_type_list_t;

typedef struct psd_trigger_type_list_p psd_trigger_type_list_p;

psd_trigger_type_list_t *psd_trigger_type_list_create();

psd_trigger_type_list_t *psd_trigger_type_list_incref(psd_trigger_type_list_t *list);

void psd_trigger_type_list_decref(psd_trigger_type_list_t *list);

size_t psd_trigger_type_list_size(const psd_trigger_type_list_t *list);

psd_trigger_type_list_p *psd_trigger_type_list_first(const psd_trigger_type_list_t *list);

psd_trigger_type_list_p *psd_trigger_type_list_next(const psd_trigger_type_list_p *position);

psd_trigger_type_list_p *psd_trigger_type_list_last(const psd_trigger_type_list_t *list);

int psd_trigger_type_list_ins_next(psd_trigger_type_list_t *list, psd_trigger_type_list_p *position, psd_trigger_type_t *type);

int psd_trigger_type_list_rem_next(psd_trigger_type_list_t *list, psd_trigger_type_list_p *position, psd_trigger_type_t **type);

int psd_trigger_type_list_del_next(psd_trigger_type_list_t *list, psd_trigger_type_list_p *position);

psd_trigger_type_t *psd_trigger_type_list_get_type(psd_trigger_type_list_p *position);


/***** Pulse Trigger Call Object Declarations *****/

typedef struct psd_trigger_call_t psd_trigger_call_t;

psd_trigger_call_t *psd_trigger_call_create(psd_trigger_type_t *type, param_list_t *params);

psd_trigger_call_t *psd_trigger_call_incref(psd_trigger_call_t *call);

void psd_trigger_call_decref(psd_trigger_call_t *call);

int psd_trigger_call_print_with_padding(const psd_trigger_call_t *call, FILE *stream, const char *pad);


/***** Pulse Trigger Call List Object Declarations *****/

typedef struct psd_trigger_call_list_t psd_trigger_call_list_t;

typedef struct psd_trigger_call_list_p psd_trigger_call_list_p;

psd_trigger_call_list_t *psd_trigger_call_list_create();

psd_trigger_call_list_t *psd_trigger_call_list_incref(psd_trigger_call_list_t *list);

void psd_trigger_call_list_decref(psd_trigger_call_list_t *list);

size_t psd_trigger_call_list_size(const psd_trigger_call_list_t *list);

psd_trigger_call_list_p *psd_trigger_call_list_first(const psd_trigger_call_list_t *list);

psd_trigger_call_list_p *psd_trigger_call_list_next(const psd_trigger_call_list_p *position);

psd_trigger_call_list_p *psd_trigger_call_list_last(const psd_trigger_call_list_t *list);

int psd_trigger_call_list_ins_next(psd_trigger_call_list_t *list, psd_trigger_call_list_p *position, psd_trigger_call_t *call);

int psd_trigger_call_list_rem_next(psd_trigger_call_list_t *list, psd_trigger_call_list_p *position, psd_trigger_call_t **call);

int psd_trigger_call_list_del_next(psd_trigger_call_list_t *list, psd_trigger_call_list_p *position);

psd_trigger_call_t *psd_trigger_call_list_get_call(const psd_trigger_call_list_p *position);

psd_trigger_call_t *psd_trigger_call_list_get_call_for_index(const psd_trigger_call_list_t *list, size_t index);

param_list_type_t *psd_trigger_call_list_get_output_keys(const psd_trigger_call_list_t *list);

int psd_trigger_call_list_exec(psd_trigger_call_list_t *list, param_list_t **outputs);

int psd_trigger_call_list_print_calls(const psd_trigger_call_list_t *list, FILE *stream);


/***** Pulse Trigger Type Manager Object Declarations *****/

typedef struct psd_trigger_tm_t psd_trigger_tm_t;

psd_trigger_tm_t *psd_trigger_tm_create();

psd_trigger_tm_t *psd_trigger_tm_incref(psd_trigger_tm_t *tm);

void psd_trigger_tm_decref(psd_trigger_tm_t *tm);

param_list_tm_t *psd_trigger_tm_get_param_tm(const psd_trigger_tm_t *tm);

int psd_trigger_tm_define_type(psd_trigger_tm_t *tm, const char *name, psd_trigger_method_f method, const char *param_typename, size_t data_num);

psd_trigger_type_t *psd_trigger_tm_search(psd_trigger_tm_t *tm, const char *name);

psd_trigger_call_list_t *psd_trigger_tm_build_call_list(psd_trigger_tm_t *tm, param_list_t *procedure, param_list_t *data_inputs);


/***** Pulse Calculation Type Object Declarations *****/

typedef struct psd_calc_type_t psd_calc_type_t;

typedef int (*psd_calc_method_f)(param_list_t *params, double **inputs, point_list_p **positions, double *result);

psd_calc_type_t *psd_calc_type_create(const char *name, psd_calc_method_f method, param_list_type_t *param_type, size_t input_num, size_t pos_input_num);

psd_calc_type_t *psd_calc_type_incref(psd_calc_type_t *type);

void psd_calc_type_decref(psd_calc_type_t *type);


/***** Pulse Calculation Type List Object Declarations *****/

typedef struct psd_calc_type_list_t psd_calc_type_list_t;

typedef struct psd_calc_type_list_p psd_calc_type_list_p;

psd_calc_type_list_t *psd_calc_type_list_create();

psd_calc_type_list_t *psd_calc_type_list_incref(psd_calc_type_list_t *list);

void psd_calc_type_list_decref(psd_calc_type_list_t *list);

size_t psd_calc_type_list_size(const psd_calc_type_list_t *list);

psd_calc_type_list_p *psd_calc_type_list_first(const psd_calc_type_list_t *list);

psd_calc_type_list_p *psd_calc_type_list_next(const psd_calc_type_list_p *position);

psd_calc_type_list_p *psd_calc_type_list_last(const psd_calc_type_list_t *list);

int psd_calc_type_list_ins_next(psd_calc_type_list_t *list, psd_calc_type_list_p *position, psd_calc_type_t *type);

int psd_calc_type_list_rem_next(psd_calc_type_list_t *list, psd_calc_type_list_p *position, psd_calc_type_t **type);

int psd_calc_type_list_del_next(psd_calc_type_list_t *list, psd_calc_type_list_p *position);

psd_calc_type_t *psd_calc_type_list_get_type(psd_calc_type_list_p *position);


/***** Pulse Calculation Call Object Declarations *****/

typedef struct psd_calc_call_t psd_calc_call_t;

psd_calc_call_t *psd_calc_call_create(psd_calc_type_t *type, param_list_t *params);

psd_calc_call_t *psd_calc_call_incref(psd_calc_call_t *call);

void psd_calc_call_decref(psd_calc_call_t *call);

int psd_calc_call_print_with_padding(const psd_calc_call_t *call, FILE *stream, const char *pad);


/***** Pulse Trigger Call List Object Declarations *****/

typedef struct psd_calc_call_list_t psd_calc_call_list_t;

typedef struct psd_calc_call_list_p psd_calc_call_list_p;

psd_calc_call_list_t *psd_calc_call_list_create();

psd_calc_call_list_t *psd_calc_call_list_incref(psd_calc_call_list_t *list);

void psd_calc_call_list_decref(psd_calc_call_list_t *list);

size_t psd_calc_call_list_size(const psd_calc_call_list_t *list);

psd_calc_call_list_p *psd_calc_call_list_first(const psd_calc_call_list_t *list);

psd_calc_call_list_p *psd_calc_call_list_next(const psd_calc_call_list_p *position);

psd_calc_call_list_p *psd_calc_call_list_last(const psd_calc_call_list_t *list);

int psd_calc_call_list_ins_next(psd_calc_call_list_t *list, psd_calc_call_list_p *position, psd_calc_call_t *call);

int psd_calc_call_list_rem_next(psd_calc_call_list_t *list, psd_calc_call_list_p *position, psd_calc_call_t **call);

int psd_calc_call_list_del_next(psd_calc_call_list_t *list, psd_calc_call_list_p *position);

psd_calc_call_t *psd_calc_call_list_get_call(const psd_calc_call_list_p *position);

psd_calc_call_t *psd_calc_call_list_get_call_for_index(const psd_calc_call_list_t *list, size_t index);

param_list_type_t *psd_calc_call_list_get_output_keys(const psd_calc_call_list_t *list);

double psd_calc_call_list_exec(psd_calc_call_list_t *list, param_list_t **outputs);

int psd_calc_call_list_print_calls(const psd_calc_call_list_t *list, FILE *stream);


/***** Pulse Calculation Type Manager Object Declarations *****/

typedef struct psd_calc_tm_t psd_calc_tm_t;

psd_calc_tm_t *psd_calc_tm_create();

psd_calc_tm_t *psd_calc_tm_incref(psd_calc_tm_t *tm);

void psd_calc_tm_decref(psd_calc_tm_t *tm);

param_list_tm_t *psd_calc_tm_get_param_tm(const psd_calc_tm_t *tm);

int psd_calc_tm_define_type(psd_calc_tm_t *tm, const char *name, psd_calc_method_f method, const char *param_typename, size_t input_num, size_t pos_input_num);

psd_calc_type_t *psd_calc_tm_search(psd_calc_tm_t *tm, const char *name);

psd_calc_call_list_t *psd_calc_tm_build_call_list(psd_calc_tm_t *tm, param_list_t *procedure, param_list_t *value_inputs, param_list_t *pos_inputs);





#endif