/* @(#)pm_view.h	3.1 07 Dec 1990 */

typedef enum { PV_SORT_TIME, PV_SORT_CLASS, PV_SORT_STATE} pv_sort_t;

typedef struct {
    Bool pv_dirty;
    int pv_n;			/* # of processes in view. */
    pm_task_t **pv_tasks;	/* ptr to array of tasks, indexed by item */
    Server_image *pv_glyphs;		/* ptr to array of glyphs, ... */
    char **pv_pnames;		/* ptr to array of print strings, ... */
} pm_process_view_t;

extern pm_process_view_t *pm_BuildProcessView();
extern void pm_DestroyProcessView();
extern pm_task_t *pm_FindTaskInView();
