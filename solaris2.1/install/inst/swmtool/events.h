#ident  "@(#)events.h 1.2 92/07/09"

#include <xview/xview.h>
#include <xview/notify.h>

#define	INTERNAL_CLIENT_EVENT	0x7ff0

typedef enum client_event_type {
	CLIENT_RESET,
	CLIENT_START_MEDIA,
	CLIENT_START_MODULE,
	CLIENT_COMPLETE_MODULE,
	CLIENT_START_HOST,
	CLIENT_COMPLETE_HOST,
	CLIENT_START_SHARE,
	CLIENT_START_ADMIN,
	CLIENT_START_RMOUNT
} Client_event_type;

typedef	caddr_t	Client_event_arg;

/*
 * The client_event structure is overlaid
 * upon the Event parameter and is used
 * for internal events having to do with
 * initialization, installation, and removal.
 */
typedef	struct client_event {
	short			ce_code;	/* always CLIENT_EVENT_MAGIC */
	Client_event_type	ce_type;
	Client_event_arg	ce_arg;
} Client_event;

extern void		post_next_pkg_event(Client_event_arg);

extern Notify_value	start_media_event(
	Xv_window, Notify_event, Notify_arg, Notify_event_type);
extern Notify_value	start_module_event(
	Xv_window, Notify_event, Notify_arg, Notify_event_type);
extern Notify_value	complete_module_event(
	Xv_window, Notify_event, Notify_arg, Notify_event_type);
extern Notify_value	start_host_event(
	Xv_window, Notify_event, Notify_arg, Notify_event_type);
extern Notify_value	reset_event(
	Xv_window, Notify_event, Notify_arg, Notify_event_type);
extern Notify_value	start_share_event(
	Xv_window, Notify_event, Notify_arg, Notify_event_type);
extern Notify_value	start_admin_event(
	Xv_window, Notify_event, Notify_arg, Notify_event_type);
extern Notify_value	start_rmount_event(
	Xv_window, Notify_event, Notify_arg, Notify_event_type);

extern Notify_value	complete_host_event(
	Xv_window, int, int *, struct rusage *);
extern Notify_value	complete_spool_event(
	Xv_window, int, int *, struct rusage *);
extern Notify_value	complete_share_event(
	Xv_window, int, int *, struct rusage *);

extern Notify_value	get_input_event(Notify_client, int);
extern Notify_value	get_output_event(Notify_client, int);
extern Notify_value	on_signal_event(Notify_client, int, Notify_signal_mode);
