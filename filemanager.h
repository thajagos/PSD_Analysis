#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <stddef.h>
#include <stdio.h>


/***** General File Manager Declarations *****/

typedef struct fm_manager_t fm_manager_t;

typedef enum FM_FILE_STATUS {FM_FILE_ERROR, FM_FILE_OPEN, FM_FILE_CLOSED} FM_FILE_STATUS;

typedef enum FM_FILE_IOTYPE {FM_FILE_READ, FM_FILE_WRITE, FM_FILE_APPEND} FM_FILE_IOTYPE;


/***** File Reference Object Declarations *****/

typedef struct fm_fileref_t fm_fileref_t;

fm_fileref_t *fm_fileref_create(fm_manager_t *manager, const char *path, FM_FILE_IOTYPE type);

fm_fileref_t *fm_fileref_incref(fm_fileref_t *file);

void fm_fileref_decref(fm_fileref_t *file);

const char *fm_fileref_path(fm_fileref_t *file);

const char *fm_fileref_name(fm_fileref_t *file);

const char *fm_fileref_directory(fm_fileref_t *file);

FM_FILE_STATUS fm_fileref_status(fm_fileref_t *file);

FM_FILE_IOTYPE fm_fileref_iotype(fm_fileref_t *file);

FILE *fm_fileref_stream(fm_fileref_t *file);


/***** File Manager Object Declarations *****/

typedef struct fm_manager_active_p fm_manager_active_p;

typedef struct fm_manager_inactive_p fm_manager_inactive_p;

fm_manager_t *fm_manager_create();

fm_manager_t *fm_manager_incref(fm_manager_t *manager);

void fm_manager_decref(fm_manager_t *manager);

size_t fm_manager_active_size(const fm_manager_t *manager);

size_t fm_manager_maxactive(fm_manager_t *manager);

fm_manager_active_p *fm_manager_active_first(const fm_manager_t *manager);

fm_manager_active_p *fm_manager_active_next(const fm_manager_active_p *position);

fm_manager_active_p *fm_manager_active_prev(const fm_manager_active_p *position);

fm_manager_active_p *fm_manager_active_last(const fm_manager_t *manager);

int fm_manager_active_ins_next(fm_manager_t *manager, fm_manager_active_p *position, fm_fileref_t *file);

int fm_manager_active_ins_prev(fm_manager_t *manager, fm_manager_active_p *position, fm_fileref_t *file);

int fm_manager_active_remove(fm_manager_t *manager, fm_manager_active_p *position, fm_fileref_t **file);

int fm_manager_active_delete(fm_manager_t *manager, fm_manager_active_p *position);

fm_fileref_t *fm_manager_active_get_fileref(fm_manager_active_p *position);

size_t fm_manager_inactive_size(const fm_manager_t *manager);

fm_manager_inactive_p *fm_manager_inactive_first(const fm_manager_t *manager);

fm_manager_inactive_p *fm_manager_inactive_next(const fm_manager_inactive_p *position);

fm_manager_inactive_p *fm_manager_inactive_prev(const fm_manager_inactive_p *position);

fm_manager_inactive_p *fm_manager_inactive_last(const fm_manager_t *manager);

int fm_manager_inactive_ins_next(fm_manager_t *manager, fm_manager_inactive_p *position, fm_fileref_t *file);

int fm_manager_inactive_ins_prev(fm_manager_t *manager, fm_manager_inactive_p *position, fm_fileref_t *file);

int fm_manager_inactive_remove(fm_manager_t *manager, fm_manager_inactive_p* position, fm_fileref_t **file);

int fm_manager_inactive_delete(fm_manager_t *manager, fm_manager_inactive_p *position);

fm_fileref_t *fm_manager_inactive_get_fileref(fm_manager_inactive_p *position);

fm_fileref_t *fm_manager_create_fileref_active(fm_manager_t *manager, const char *path, FM_FILE_IOTYPE type);

fm_fileref_t *fm_manager_create_fileref_inactive(fm_manager_t *manager, const char *path, FM_FILE_IOTYPE type);

int fm_manager_make_active(fm_manager_t *manager, fm_manager_inactive_p *position);

int fm_manager_make_inactive(fm_manager_t *manager, fm_manager_active_p *position);

int fm_manager_print_active_paths(const fm_manager_t *manager, FILE *output);

int fm_manager_print_inactive_paths(const fm_manager_t *manager, FILE *output);


/***** File Reference List Object Declarations *****/

typedef struct fm_reflist_t fm_reflist_t;

typedef struct fm_reflist_p fm_reflist_p;

fm_reflist_t *fm_reflist_create();

fm_reflist_t *fm_reflist_incref(fm_reflist_t *list);

void fm_reflist_decref(fm_reflist_t *list);

size_t fm_reflist_size(const fm_reflist_t *list);

fm_reflist_p *fm_reflist_first(const fm_reflist_t *list);

fm_reflist_p *fm_reflist_next(const fm_reflist_p *position);

fm_reflist_p *fm_reflist_last(const fm_reflist_t *list);

int fm_reflist_ins_next(fm_reflist_t *list, fm_reflist_p *position, fm_fileref_t *file);

int fm_reflist_rem_next(fm_reflist_t *list, fm_reflist_p *position, fm_reflist_t **file);

int fm_reflist_del_next(fm_reflist_t *list, fm_reflist_p *position);

fm_fileref_t *fm_reflist_get_fileref(const fm_reflist_p *position);

fm_reflist_t *fm_reflist_copy(const fm_reflist_t *list);

int fm_reflist_print_paths(const fm_reflist_t *list, FILE *output);


#endif