#ifndef PARAMETERS_H
#define PARAMETERS_H

#include <stdarg.h>
#include <stdbool.h>

/***** General Parameter Declarations *****/

typedef enum PARAM_VALUE_TYPE {PARAM_VALUE_ERROR, PARAM_VALUE_STRING, PARAM_VALUE_INT,  PARAM_VALUE_REAL, PARAM_VALUE_BOOL, PARAM_VALUE_LIST, PARAM_VALUE_POINTER, PARAM_VALUE_OBJECT, PARAM_VALUE_TYPECOUNT} PARAM_VALUE_TYPE;

const char *param_string_for_valuetype(PARAM_VALUE_TYPE valuetype);


/***** Parameter Object Declarations *****/

typedef struct param_t param_t;


/***** Parameter List Object Declarations *****/

typedef struct param_list_t param_list_t;

typedef struct param_list_p param_list_p;


/***** Parameter Object Method Declarations *****/

param_t *param_create(const char *key, PARAM_VALUE_TYPE type, void *data, size_t size, void (*dtor)(void *));

param_t *param_incref(param_t *param);

void param_decref(param_t *param);

char *param_key(const param_t *param);

PARAM_VALUE_TYPE param_type(const param_t *param);

void *param_get_value(const param_t *param);

char *param_get_string(const param_t *param);

long long param_get_int(const param_t *param, int *err);

double param_get_real(const param_t *param);

bool param_get_bool(const param_t *param);

param_list_t *param_get_list(const param_t *param);

void *param_get_pointer(const param_t *param);

void *param_get_object(const param_t *param);

int param_set_value(param_t *param, const char *key, PARAM_VALUE_TYPE type, void *data, size_t size, void (*dtor)(void *));

param_t *param_copy(const param_t *param);


/***** Parameter List Object Method Declarations *****/

param_list_t *param_list_create(const char *typename);

param_list_t *param_list_incref(param_list_t *list);

void param_list_decref(param_list_t *list);

char *param_list_type(const param_list_t *list);

size_t param_list_size(const param_list_t *list);

param_list_p *param_list_first(const param_list_t *list);

param_list_p *param_list_next(const param_list_p *position);

param_list_p *param_list_last(const param_list_t *list);

int param_list_ins_next(param_list_t *list, param_list_p *position, param_t *param);

int param_list_rem_next(param_list_t *list, param_list_p *position, param_t **param);

int param_list_del_next(param_list_t *list, param_list_p *position);

param_t *param_list_get_param(const param_list_p *position);

param_t *param_list_get_param_for_key(const param_list_t *list, const char *key);

PARAM_VALUE_TYPE param_list_get_value_type(const param_list_t *list, const char *key);

void *param_list_get_value(const param_list_t *list, const char *key);

char *param_list_get_string(const param_list_t *list, const char *key);

void *param_list_get_pointer(const param_list_t *list, const char *key, int *err);

void *param_list_get_object(const param_list_t *list, const char *key, int *err);

long long param_list_get_int(const param_list_t *list, const char *key, int *err);

double param_list_get_real(const param_list_t *list, const char *key);

bool param_list_get_bool(const param_list_t *list, const char *key);

param_list_t *param_list_get_list(const param_list_t *list, const char *key);

int param_list_set_value(param_list_t *list, const char *key, PARAM_VALUE_TYPE type, void *data, size_t size, void (*dtor)(void *self));

param_list_t *param_list_copy(const param_list_t *list);

int param_list_print_values(const param_list_t *list, FILE *stream);


/***** Parameter List Type Object Declarations *****/

typedef struct param_list_type_t param_list_type_t;

typedef struct param_list_type_p param_list_type_p;

typedef struct param_list_type_kvp param_list_type_kvp;

param_list_type_t *param_list_type_create(const char *name);

param_list_type_t *param_list_type_incref(param_list_type_t *type);

void param_list_type_decref(param_list_type_t *type);

const char *param_list_type_name(const param_list_type_t *type);

size_t param_list_type_size(const param_list_type_t *type);

param_list_type_p *param_list_type_first(const param_list_type_t *type);

param_list_type_p *param_list_type_next(const param_list_type_p *position);

param_list_type_p *param_list_type_last(const param_list_type_t *type);

int param_list_type_ins_next(param_list_type_t *type, param_list_type_p *position, param_list_type_kvp *kvp);

int param_list_type_rem_next(param_list_type_t *type, param_list_type_p *position, param_list_type_kvp **kvp);

int param_list_type_del_next(param_list_type_t *type, param_list_type_p *position, param_list_type_kvp *kvp);

param_list_type_kvp *param_list_type_get_kvp(const param_list_type_p *position);

param_list_type_kvp *param_list_type_get_kvp_for_key(const param_list_type_t *type, const char *key);

int param_list_type_kvp_set_key(param_list_type_kvp *kvp, const char *key);

int param_list_type_kvp_set_valuetype(param_list_type_kvp *kvp, PARAM_VALUE_TYPE valuetype);

const char *param_list_type_get_key(const param_list_type_p *position);

PARAM_VALUE_TYPE param_list_type_get_valuetype(const param_list_type_p *position);

int param_list_type_add_kvp(param_list_type_t *type, const char *key, PARAM_VALUE_TYPE valuetype, param_list_type_t *childtype);

int param_list_type_validate_param_list(const param_list_type_t *type, const param_list_t *list);

int param_list_type_print_kvps(const param_list_type_t *type, FILE *stream);


/***** Parameter List Type Manger Object Declarations *****/

typedef struct param_list_tm_t param_list_tm_t;

typedef struct param_list_tm_p param_list_tm_p;

param_list_tm_t *param_list_tm_create();

param_list_tm_t *param_list_tm_incref(param_list_tm_t *tm);

void param_list_tm_decref(param_list_tm_t *tm);

size_t param_list_tm_size(const param_list_tm_t *tm);

param_list_tm_p *param_list_tm_first(const param_list_tm_t *tm);

param_list_tm_p *param_list_tm_next(const param_list_tm_p *position);

param_list_tm_p *param_list_tm_last(const param_list_tm_t *tm);

int param_list_tm_ins_next(param_list_tm_t *tm, param_list_tm_p *position, param_list_type_t *type);

int param_list_tm_rem_next(param_list_tm_t *tm, param_list_tm_p *position, param_list_type_t **type);

int param_list_tm_del_next(param_list_tm_t *tm, param_list_tm_p *position);

param_list_type_t *param_list_tm_get_type(param_list_tm_p *position);

int param_list_tm_define_type(param_list_tm_t *tm, const char *name, ... );	// ex.: param_list_tm_define_type(tm, "newtype", "key", VALUE_TYPE, NULL);

param_list_type_t *param_list_tm_search(param_list_tm_t *tm, const char *name);


/***** Generic Parameter Data Object Type Declarations *****/

typedef struct param_data_t param_data_t;

param_data_t *param_data_incref(param_data_t *data);

void param_data_decref(param_data_t *data);

param_list_t *param_data_build_list_for_type(param_data_t *data, param_list_type_t *type);


/***** Parameter JSON Data Object Declarations *****/

param_data_t *param_data_json_create(FILE *stream);

param_list_t *param_json_build_list_for_type(param_list_tm_t *tm, const char *typename, FILE *stream);

param_list_t *param_json_build_list_no_type(const char *name, FILE *stream);












#endif