#ifndef lint
static  char sccsid[] = "@(#)convert3-2.c 1.26 91/07/25 Copyr 1991 Sun Microsystems, Inc.";
#endif
/* convert3-2.c */

#include <string.h>
#include <rpc/rpc.h>
#include "util.h"
#include "rtable3.h"
#include "rtable2.h"


/**************** DATA TYPE (3->2) CONVERSION ROUTINES **************/
static Buffer_2
buffer3_to_buffer2(b)
	Buffer b;
{
	Buffer copy = "";
	if (b!=NULL) copy = cm_strdup(b);
	return(copy);
}

void
id3_to_id2(old, new)
        Id *old; Id_2 *new;
{
        if ((old==NULL) || (new==NULL)) return;	
        new->tick = old->tick;
        new->key = old->key;
}

static void
apptid3_to_apptid2(old, new)
        Apptid *old; Apptid_2 *new;
{
	extern Appt_2 *appt3_to_appt2();
        if (old==NULL || new==NULL) return;
        id3_to_id2(old->oid, new->oid);
        new->new_appt = appt3_to_appt2(old->new_appt);
}

static Tag_2
tag3_to_tag2(t)
	Tag *t;
{
	if (t==NULL) return(otherTag_2);
	switch(t->tag) {
	case appointment:
		return(appointment_2);
	case reminder:
		return(reminder_2);
	case otherTag:
	case holiday:
	case toDo:
	default:
		return(otherTag_2);
	}
}

static Period_2
period3_to_period2(p)
	Period *p;
{
	if (p==NULL) return(otherPeriod_2);
        switch (p->period) {
        case single:
                return(single_2);
        case daily:
                return(daily_2);
        case weekly:
                return(weekly_2);
	case biweekly:
		return(biweekly_2);
	case monthly:
		return(monthly_2);
        case yearly:
                return(yearly_2);
        case nthWeekday:
                return(nthWeekday_2);
        case everyNthDay:
                return(everyNthDay_2);
        case everyNthWeek:
                return(everyNthWeek_2);
        case everyNthMonth:
                return(everyNthMonth_2);
        case otherPeriod:
                return(otherPeriod_2);
        default:
                return(single_2);
        }
}

static Attribute_2 *
atr3_to_atr2(a)
        Attribute *a;
{
        Attribute_2 *new;
	if (a==NULL) return((Attribute_2 *)NULL);

	new = (Attribute_2*)make_attr();
        new->attr = cm_strdup(a->attr);
        new->value = cm_strdup(a->value);
        return(new);
}
 
Attribute_2 *
attr3_to_attr2(l)
        Attribute *l;
{
        Attribute_2 *c;
        extern Attribute_2 *attr3_to_attr2();
 
        if (l==NULL) return((Attribute_2 *)NULL);
        c = atr3_to_atr2(l);
        c->next = attr3_to_attr2(l->next);
        return(c);
}

static Except_2 *
except3_to_except2(e)
        Except *e;
{
        Except_2 *new;

	if (e==NULL) return((Except_2 *)NULL);
	new = (Except_2 *)ckalloc(sizeof(Except_2));
        new->ordinal = e->ordinal;
        new->next=NULL;
        return(new);
}
 
static Except_2 *
excpt3_to_excpt2(l)
        Except *l;
{
        Except_2 *c;
        extern Except_2 *excpt3_to_excpt2();
        
        if (l==NULL) return((Except_2 *)NULL);
        c = except3_to_except2(l);
        c->next = excpt3_to_excpt2(l->next);
        return(c);
}

static Appt_2 *
a3_to_a2(a3)
        Appt *a3;
{
        Appt_2 *a2;
	struct Attribute *item;

        if (a3==NULL) return((Appt_2 *)NULL);
        a2  = (Appt_2 *)ckalloc(sizeof(Appt_2));
        id3_to_id2(&(a3->appt_id), &(a2->appt_id));
        a2->tag = tag3_to_tag2(a3->tag);
        a2->duration = a3->duration;
        a2->ntimes = a3->ntimes;
        a2->what = buffer3_to_buffer2(a3->what);
        a2->script = "";
        a2->period = period3_to_period2(&(a3->period));
        a2->author = buffer3_to_buffer2(a3->author);
        a2->client_data = buffer3_to_buffer2(a3->client_data);
        a2->attr = attr3_to_attr2(a3->attr);

	/* Pick the mailto field out of the attribute list
	   client data field; put it back into the appt struct
	   proper.
	*/
	item = a3->attr;
	while(item!=NULL) {
		if (strcmp(item->attr, "ml")==0) {
			a2->mailto=buffer3_to_buffer2(item->clientdata);
			break;
		}
		item=item->next;
	}

        a2->exception = excpt3_to_excpt2(a3->exception);
        a2->next = NULL;
        return(a2);    
}

Appt_2 *
appt3_to_appt2(l)
        Appt *l;
{
        Appt_2 *c;
        extern Appt_2 *a3_to_a2();
        
        if (l==NULL) return((Appt_2 *)NULL);
        c = a3_to_a2(l);
        c->next = appt3_to_appt2(l->next);
        return(c);
}

static Abb_Appt_2 *
ab3_to_ab2(ab)
        Abb_Appt *ab;
{
        Abb_Appt_2 *new;

	if (ab==NULL) return((Abb_Appt_2 *)NULL);
	new = (Abb_Appt_2 *)ckalloc(sizeof(Abb_Appt_2));
        id3_to_id2(&(ab->appt_id), &(new->appt_id));
        new->what = buffer3_to_buffer2(ab->what);
        new->duration = ab->duration;
        new->period = period3_to_period2(&(ab->period));
        new->next = NULL;
        return(new);
}

static Abb_Appt_2 *
abb3_to_abb2(l)
        Abb_Appt *l;
{
        Abb_Appt_2 *c;
        extern Abb_Appt_2 *abb3_to_abb2();

        if (l==NULL) return((Abb_Appt_2 *)NULL);
        c =  ab3_to_ab2(l);
        c->next = abb3_to_abb2(l->next);
        return(c);
}

static Reminder_2 *
reminder3_to_reminder2(r)
        Reminder *r;
{
        Reminder_2 *new;

	if (r==NULL) return((Reminder_2 *)NULL);
	new = (Reminder_2 *)ckalloc(sizeof(Reminder_2));
        id3_to_id2(&(r->appt_id), &(new->appt_id));
        new->tick = r->tick;
        new->attr = (*(attr3_to_attr2(&(r->attr))));
        new->next = NULL;
        return(new);
}

Reminder_2 *
rem3_to_rem2(l)
        Reminder *l;
{
        Reminder_2 *c;
        extern Reminder_2 *rem3_to_rem2();

        if (l==NULL) return((Reminder_2 *)NULL);
        c = reminder3_to_reminder2(l);
        c->next = rem3_to_rem2(l->next);
        return(c);
}

Uid_2 *
uid3_to_uid2(ui)
        Uid *ui;
{
        Uid_2 *new;
        extern Uid_2 *uid3_to_uid2();

        if (ui==NULL) return((Uid_2 *)NULL);
        new = (Uid_2 *)ckalloc(sizeof(Uid_2));
        id3_to_id2(
                &(ui->appt_id),
                &(new->appt_id));
        new->next = uid3_to_uid2(ui->next);
        return(new);
}

Range_2 *
range3_to_range2(l)
	Range *l;
{
	Range_2 *new;
	extern Range_2 *range3_to_range2();

	if (l==NULL) return((Range_2 *)NULL);
	new = (Range_2 *)ckalloc(sizeof(Range_2));
	new->key1 = l->key1;
	new->key2 = l->key2;
	new->next = range3_to_range2(l->next);
	return(new);
}
	
static Table_Args_Type
argstag3_to_argstag2(t)
        Table_Args_Type t;
{
        switch(t) {
        case TICK_3:
                return(TICK_2);
        case APPTID:
                return(APPTID_2);
        case UID:
                return(UID_2);
        case APPT:
                return(APPT_2);
        case RANGE:
                return(RANGE_2);
        default:
                return(TICK_2);
        }
}

static void
args3_to_args2(old, new)
	Args *old; Args_2 *new;
{
	if (old==NULL || new==NULL) return;
	new->tag = argstag3_to_argstag2(old->tag);
	switch(old->tag) {
	case TICK_3:
		new->Args_2_u.tick = old->Args_u.tick;
		break;
	case APPTID:
		new->Args_2_u.apptid.oid = (Id_2 *)ckalloc(sizeof(Id_2));
		apptid3_to_apptid2(
			&(old->Args_u.apptid),
			&(new->Args_2_u.apptid));
		break;
	case UID:
		new->Args_2_u.key = uid3_to_uid2(
			old->Args_u.key);
		break;
	case APPT:
		new->Args_2_u.appt = appt3_to_appt2(
			old->Args_u.appt);
		break;
	case RANGE:
		new->Args_2_u.range = range3_to_range2(
			old->Args_u.range);
		break;
	default:
		break;
	}
}

Table_Args_2 *
tableargs3_to_tableargs2(a)
	Table_Args *a;
{
	Table_Args_2 *new;
	
	if (a==NULL) return((Table_Args_2 *)NULL);
	new = (Table_Args_2 *)ckalloc(sizeof(Table_Args_2));
	new->target = buffer3_to_buffer2(a->target);
	args3_to_args2(&(a->args), &(new->args));
	return(new);
}

Access_Status_2
accstat3_to_accstat2(s)
	Access_Status s;
{
	switch(s) {
	case access_ok:
		return(access_ok_2);
	case access_added:
		return(access_added_2);
	case access_removed:
		return(access_removed_2);
	case access_failed:
		return(access_failed_2);
	case access_exists:
		return(access_exists_2);
	case access_partial:
		return(access_partial_2);
	case access_other:
		return(access_other_2);
	default:
		return(access_other_2);
	}
}

static Table_Res_Type_2
tablerestype3_to_tablerestype2(t)
	Table_Res_Type t;
{
	switch(t) {
	case AP:
		return(AP_2);
	case RM:
		return(RM_2);
	case AB:
		return(AB_2);
	case ID:
		return(ID_2);
	default:
		return(AP_2);
	}
}

static void
tablereslist3_to_tablereslist2(from, to)
        Table_Res_List *from;
        Table_Res_List_2 *to;
{
        if (from==NULL || to==NULL) return;
        to->tag = tablerestype3_to_tablerestype2(from->tag);
        switch (from->tag) {
        case AP:
                to->Table_Res_List_2_u.a = appt3_to_appt2(
                        from->Table_Res_List_u.a);
                break;
        case RM:
                to->Table_Res_List_2_u.r = rem3_to_rem2(
                        from->Table_Res_List_u.r);
                break;
        case AB:
                to->Table_Res_List_2_u.b = abb3_to_abb2(
                        from->Table_Res_List_u.b);
                break;
        case ID:
                to->Table_Res_List_2_u.i = uid3_to_uid2(
                        from->Table_Res_List_u.i);
        default:
                return;
        }
}
 
Table_Res_2 *
tableres3_to_tableres2(r)
        Table_Res *r;
{
        Table_Res_2 *new;

	if (r==NULL) return((Table_Res_2 *)NULL);
	new = (Table_Res_2 *)ckalloc(sizeof(Table_Res_2));
        new->status = accstat3_to_accstat2(r->status);
        tablereslist3_to_tablereslist2(&(r->res), &(new->res));
        return(new);
}

Registration_Status_2 
regstat3_to_regstat2(s)
	Registration_Status s;
{
	switch (s) {
	case registered:
		return(registered_2);
	case failed:
		return(failed_2);
	case deregistered:
		return(deregistered_2);
	case confused:
		return(confused_2);
	default:
		return(failed_2);
	}
}

static Registration_2 *
registration3_to_registration2(r)
        Registration *r;
{
        Registration_2 *new;
 
        if (r==NULL) return((Registration_2 *)NULL);
        new = (Registration_2 *)ckalloc(sizeof(Registration_2));
        new->target = buffer3_to_buffer2(r->target);
        new->prognum = r->prognum;
        new->versnum = r->versnum;
        new->procnum = r->procnum;
        new->next = NULL;
        return(new);
}
 
Registration_2 *
reg3_to_reg2(l)
        Registration_2 *l;
{
        Registration_2 *c;
        extern Registration_2 *reg3_to_reg2();
 
        if (l==NULL) return((Registration_2 *)NULL);
        c = registration3_to_registration2(l);
        c->next = reg3_to_reg2(l->next);
        return(c);
}

int
acctype3_to_acctype2(t)
        int t;
{
	return(t);
}
 
static Access_Entry_2 *
accentry3_to_accentry2(e)
        Access_Entry *e;
{
        Access_Entry_2 *new;

	if (e==NULL) return((Access_Entry_2 *)NULL);
	new = (Access_Entry_2 *)ckalloc(sizeof(Access_Entry_2));
        new->who = buffer3_to_buffer2(e->who);
        new->access_type = acctype3_to_acctype2(e->access_type);
        new->next = NULL;
        return(new);
}

Access_Entry_2 *
acclist3_to_acclist2(l)
        Access_Entry *l;
{
        Access_Entry_2 *c;
        extern Access_Entry_2 *acclist3_to_acclist2();
 
        if (l==NULL) return((Access_Entry_2 *)NULL);
        c = accentry3_to_accentry2(l);
        c->next = acclist3_to_acclist2(l->next);
        return(c);
}
 
Access_Args_2 *
accargs3_to_accargs2(a)
        Access_Args *a;
{
        Access_Args_2 *new;

	if (a==NULL) return((Access_Args_2 *)NULL);
	new = (Access_Args_2 *)ckalloc(sizeof(Access_Args_2));
        new->target = buffer3_to_buffer2(a->target);
        new->access_list = acclist3_to_acclist2(a->access_list);
        return(new);
}

Table_Status_2
tablestat3_to_tablestat2(s)
	Table_Status s;
{
	switch(s) {
	case ok:
		return(ok_2);
	case duplicate:
		return(duplicate_2);
	case badtable:
		return(badtable_2);
	case notable:
		return(notable_2);
	case denied:
		return(denied_2);
	case other:
		return(other_2);
	default:
		return(other_2);
	}
}

