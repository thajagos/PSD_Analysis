#ifndef FILEMANAGER_H
#define FILEMANAGER_H


/***** General File Manager Declarations *****/

typedef enum FM_FILE_STATUS {FM_FILE_ERROR, FM_FILE_OPEN, FM_FILE_CLOSED} FM_FILE_STATUS;

typedef enum FM_FILE_IOTYPE {FM_FILE_READ, FM_FILE_WRITE, FM_FILE_APPEND} FM_FILE_IOTYPE;


/***** File Reference Object Declarations *****/

typedef struct fm_fileref_t fm_fileref_t;

fm_fileref_t *fm_fileref_create(const char *path, FM_FILE_IOTYPE type);

fm_fileref_t *fm_fileref_incref(fm_fileref_t *file);

void fm_fileref_decref(fm_fileref_t *file);

const char *fm_fileref_path(fm_fileref_t *file);

const char *fm_fileref_name(fm_fileref_t *file);

const char *fm_fileref_directory(fm_fileref_t *file);

FM_FILE_STATUS fm_fileref_status(fm_fileref_t *file);

FM_FILE_IOTYPE fm_fileref_iotype(fm_fileref_t *file);

FILE *fm_fileref_stream(fm_fileref_t *file);


/***** File Manager Object Declarations *****/

typedef struct fm_manager_t fm_manager_t;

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

int fm_manager_make_active(fm_manager_t *manager, fm_manager_inactive_p *position);

int fm_manager_make_inactive(fm_manager_t *manager, fm_manager_active_p *position);

int fm_manager_print_active_list(const fm_manager_t *manager, FILE *output);

int fm_manager_print_inactive_list(const fm_manager_t *manager, FILE *output);



#endif