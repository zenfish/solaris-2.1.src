#ifndef GAINTOOL_H
#define GAINTOOL_H

extern int main (int argc, char **argv);
extern void status_loc (Window win, Event *event, caddr_t arg);
extern int done_status (Frame frame);
extern unsigned int scale_gain (unsigned int g);
extern unsigned int unscale_gain (unsigned int g);
extern int control_output_proc (Panel_item item, int value, Event *event);
extern int play_volume_proc (Panel_item item, int value, Event *event);
extern int record_volume_proc (Panel_item item, int value, Event *event);
extern int monitor_volume_proc (Panel_item item, int value, Event *event);
extern int pause_proc (Panel_item item, int value, Event *event);
extern Notify_value main_event_proc (Window window,
                                     Event *event,
                                     Notify_arg arg,
                                     Notify_event_type type);

extern int gaintool_init (void);
extern void status_loc_orig (Xv_Window win, Event *event, caddr_t arg);
extern int done_status (Frame frame);
extern unsigned int scale_gain (unsigned int g);
extern unsigned int unscale_gain (unsigned int g);
extern void main (int argc, char **argv);
extern Notify_value main_event_proc (Xv_Window win,
                                     Event *event,
                                     Notify_arg arg,
                                     Notify_event_type type);
extern void play_volume_proc (Panel_item item, int value, Event *event);
extern void record_volume_proc (Panel_item item, int value, Event *event);
extern void monitor_volume_proc (Panel_item item, int value, Event *event);
extern void control_output_proc (Panel_item item, int value, Event *event);
extern void pause_proc (Panel_item item, Event *event);
extern void props_done_proc (Frame frame);
extern Notify_value props_play_event (Xv_Window win,
                                      Event *event,
                                      Notify_arg arg,
                                      Notify_event_type type);
extern Notify_value props_rec (Xv_Window win,
                               Event *event,
                               Notify_arg arg,
                               Notify_event_type type);
extern Notify_value status_loc (Xv_Window win,
                                Event *event,
                                Notify_arg arg,
                                Notify_event_type type);

#endif
