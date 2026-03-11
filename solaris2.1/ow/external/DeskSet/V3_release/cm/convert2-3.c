#ifndef lint
static  char sccsid[] = "@(#)convert2-3.c 1.24 91/07/26 Copyr 1991 Sun Microsystems, Inc.";
#endif
/* convert2-3.c */

#include <string.h>
#include <rpc/rpc.h>
#include "util.h"
#include "rtable3.h"
#include "rtable2.h"


/**************** DATA TYPE (2->3) CONVERSION ROUTINES **************/
static Buffer
buffer2_to_buffer3(b)
        Buffer_2 b;
{
	Buffer copy = "";
	if (b!=NULL) copy = cm_strdup(b);
        return(copy);
}

static void
id2_to_id3(old, new)
        Id_2 *old; Id *new;
{
	if ((old==NULL) || (new==NULL)) return;
        new->tick = old->tick;
        new->key = old->key;
}

static void
apptid2_to_apptid3(old, new)
        Apptid_2 *old; Apptid *new;
{
	extern Appt *appt2_to_appt3();

        if (old==NULL || new==NULL) return;
        id2_to_id3(old->oid, new->oid);
        new->new_appt = appt2_to_appt3(old->new_appt);
}

static void
tag2_to_tag3(t2, t3)
	Tag_2 t2; Tag *t3;
{
	if (t3==NULL) return;
	switch(t2) {
	case appointment_2:
		t3->tag = appointment;
		t3->showtime = true;
		t3->next = NULL;
		break;
	case reminder_2:
		t3->tag = reminder;
		t3->showtime = false;
		t3->next = NULL;
		break;
	case otherTag_2:
		t3->tag = otherTag;
		t3->showtime = false;
		t3->next = NULL;
		break;
	default:
		t3->tag = appointment;	
		t3->showtime = true;
		t3->next = NULL;
		break;
	}
}

static void
period2_to_period3(p2, p3)
        Period_2 p2; Period *p3;
{
	if (p3==NULL) return;
        switch (p2) {
        case single_2:
		p3->period = single;
		p3->nth = 0;
		break;
        case daily_2:
		p3->period = daily;
		p3->nth = 0;
		break;
        case weekly_2:
		p3->period = weekly;
		p3->nth = 0;
		break;
	case biweekly_2:
		p3->period = biweekly;
		p3->nth = 0;
		break;
	case monthly_2:
		p3->period = monthly;
		p3->nth = 0;
		break;
        case yearly_2:
		p3->period = yearly;
		p3->nth = 0;
		break;
        case nthWeekday_2:
		p3->period = nthWeekday;
		p3->nth = 0;
		break;
        case everyNthDay_2:
		p3->period = everyNthDay;
		p3->nth = 0;
		break;
        case everyNthWeek_2:
		p3->period = everyNthWeek;
		p3->nth = 0;
		break;
        case everyNthMonth_2:
		p3->period = everyNthMonth;
		p3->nth = 0;
		break;
        case otherPeriod_2:
		p3->period = otherPeriod;
		p3->nth = 0;
		break;
        default:
		p3->period = single;
		p3->nth = 0;
		break;
        }
}

static Attribute *
atr2_to_atr3(a)
        Attribute_2 *a;
{
        Attribute *new;

	if (a==NULL) return((Attribute *)NULL);
	new  = make_attr();
        new->attr = cm_strdup(a->attr);
        new->value = cm_strdup(a->value);
        new->clientdata = NULL;
        return(new);
}

Attribute *
attr2_to_attr3(l)
        Attribute_2 *l;
{
        Attribute *c;
        extern Attribute *attr2_to_attr3();
 
        if (l==NULL) return((Attribute *)NULL);
        c = atr2_to_atr3(l);
        c->next = attr2_to_attr3(l->next);
        return(c);
}

static Except *
except2_to_except3(e)
	Except_2 *e;
{
	Except *new;

	if (e==NULL) return((Except *)NULL);
	new  = (Except *)ckalloc(sizeof(Except));
	new->ordinal = e->ordinal;
	new->next=NULL;
	return(new);
}

static Except *
excpt2_to_excpt3(l)
	Except_2 *l;
{
	Except *c;
	extern Except *excpt2_to_excpt3();
	
	if (l==NULL) return((Except *)NULL);
	c = except2_to_except3(l);
	c->next = excpt2_to_excpt3(l->next);
	return(c);
}

static Appt *
a2_to_a3(a2)
        Appt_2 *a2;
{
        Appt *a3;
 
        if (a2==NULL) return((Appt *)NULL);
        a3  = make_appt();
        id2_to_id3(&(a2->appt_id), &(a3->appt_id));
        tag2_to_tag3(&(a2->tag), a3->tag);
        a3->duration = a2->duration;
        a3->ntimes = a2->ntimes;
        a3->what = buffer2_to_buffer3(a2->what);
        period2_to_period3(a2->period, &(a3->period));
        a3->author = buffer2_to_buffer3(a2->author);
        a3->client_data = buffer2_to_buffer3(a2->client_data);
        a3->attr = attr2_to_attr3(a2->attr);

	/* mailto is being removed from the appt struct proper,
	   and held instead as client data on the "ml" attribute */
	if (a2->mailto != NULL) {
		struct Attribute *item = a3->attr;
		while(item!=NULL) {
			if(strcmp(item->attr, "ml")==0) {
			  item->clientdata=buffer2_to_buffer3(a2->mailto);
			  break;
			}
			item=item->next;
		}
	}

        a3->exception = excpt2_to_excpt3(a2->exception);
        a3->next = NULL;
        a3->appt_status = active;
        a3->privacy = public;
        return(a3);
}
 
Appt *
appt2_to_appt3(l)
        Appt_2 *l;
{
        Appt *c;
        extern Appt *appt2_to_appt3();
        
        if (l==NULL) return(NULL);
        c = a2_to_a3(l);
        c->next = appt2_to_appt3(l->next);
        return(c);
}

static Abb_Appt *
ab2_to_ab3(ab)
        Abb_Appt_2 *ab;
{
        Abb_Appt *new;

	if (ab==NULL) return((Abb_Appt *)NULL);
	new = (Abb_Appt *)make_abbrev_appt();
        id2_to_id3(&(ab->appt_id), &(new->appt_id));
	new->tag->tag = appointment;
	new->tag->showtime = true;
        new->what = buffer2_to_buffer3(ab->what);
        new->duration = ab->duration;
        period2_to_period3(ab->period, &(new->period));
        new->appt_status = active;
        new->privacy = public;
        new->next = NULL;
        return(new);
}
 
static Abb_Appt *
abb2_to_abb3(l)
        Abb_Appt_2 *l;
{
        Abb_Appt *c;
        extern Abb_Appt *abb2_to_abb3();
 
        if (l==NULL) return((Abb_Appt *)NULL);
        c =  ab2_to_ab3(l);
        c->next = abb2_to_abb3(l->next);
        return(c);
}

static Reminder *
reminder2_to_reminder3(r)
        Reminder_2 *r;
{
        Reminder *new;

	if (r==NULL) return((Reminder *)NULL);
	new = (Reminder *)ckalloc(sizeof(Reminder));
        id2_to_id3(&(r->appt_id), &(new->appt_id));
        new->tick = r->tick;
        new->attr = (*(attr2_to_attr3(&(r->attr))));
        new->next = NULL;
        return(new);
}
        
Reminder *
rem2_to_rem3(l)
        Reminder_2 *l;
{
        Reminder *c;
        extern Reminder *rem2_to_rem3();
        
        if (l==NULL) return((Reminder *)NULL);
        c = reminder2_to_reminder3(l);
        c->next = rem2_to_rem3(l->next);
        return(c);
}

Uid *
uid2_to_uid3(ui)
        Uid_2 *ui;
{
        Uid *new;
        extern Uid *uid2_to_uid3();
 
        if (ui==NULL) return((Uid *)NULL);
        new = (Uid *)ckalloc(sizeof(Uid));
        id2_to_id3(
                &(ui->appt_id),
                &(new->appt_id));
        new->next = uid2_to_uid3(ui->next);
        return(new);
}
 
Range *
range2_to_range3(r)
        Range_2 *r;
{
        Range *new;
        extern Range *range2_to_range3();
 
        if (r==NULL) return((Range *)NULL);
        new = (Range *)ckalloc(sizeof(Range));
        new->key1 = r->key1;
        new->key2 = r->key2;
        new->next = range2_to_range3(r->next);
        return(new);
}

static Table_Args_Type
argstag2_to_argstag3(t)
	Table_Args_Type_2 t;
{
	switch(t) {
	case TICK_2:
		return(TICK_3);
	case APPTID_2:
		return(APPTID);
	case UID_2:
		return(UID);
	case APPT_2:
		return(APPT);
	case RANGE_2:
		return(RANGE);
	default:
		return(TICK_3);
	}
}

static void
args2_to_args3(old, new)
        Args_2 *old; Args *new;
{
        if (old==NULL || new==NULL) return;
        new->tag = argstag2_to_argstag3(old->tag);
        switch(old->tag) {
        case TICK_2:
                new->Args_u.tick = old->Args_2_u.tick;
                break;
        case APPTID_2:
		new->Args_u.apptid.oid = (Id *)ckalloc(sizeof(Id));
                apptid2_to_apptid3(
                        &(old->Args_2_u.apptid),
                        &(new->Args_u.apptid));
                break;
        case UID_2:
                new->Args_u.key = uid2_to_uid3(
                        old->Args_2_u.key);
                break;
        case APPT_2:
                new->Args_u.appt = appt2_to_appt3(
                        old->Args_2_u.appt);
                break;
        case RANGE_2:
                new->Args_u.range = range2_to_range3(
                        old->Args_2_u.range);
                break;
        default:
                break;
        }
}

Table_Args *
tableargs2_to_tableargs3(a)
        Table_Args_2 *a;
{
        Table_Args *new;

	if (a==NULL) return((Table_Args *)NULL);
	new = (Table_Args *)ckalloc(sizeof(Table_Args));
        new->target = buffer2_to_buffer3(a->target);
        args2_to_args3(&(a->args), &(new->args));
	new->pid = VOIDPID;
        return(new);
}
        
Access_Status
accstat2_to_accstat3(s)
        Access_Status_2 s;
{
        switch (s) {
        case access_ok_2:
                return(access_ok);
        case access_added_2:
                return(access_added);
        case access_removed_2:
                return(access_removed);
        case access_failed_2:
                return(access_failed);
        case access_exists_2:
                return(access_exists);
        case access_partial_2:
                return(access_partial);
        case access_other_2:
        default:
                return(access_other);
        }
}

static Table_Res_Type
tablerestype2_to_tablerestype3(t)
        Table_Res_Type_2 t;
{
        switch(t) {
        case AP_2:
                return(AP);
        case RM_2:
                return(RM);
        case AB_2:
                return(AB);
        case ID_2:
                return(ID);
        default:
                return(AP);
        }
}

static void
tablereslist2_to_tablereslist3(from, to)
        Table_Res_List_2 *from;
        Table_Res_List *to;
{
        if (from==NULL || to==NULL) return;
        to->tag = tablerestype2_to_tablerestype3(from->tag);
        switch (from->tag) {
        case AP_2:
                to->Table_Res_List_u.a = appt2_to_appt3(
                        from->Table_Res_List_2_u.a);
                break;
        case RM_2:
                to->Table_Res_List_u.r = rem2_to_rem3(
                        from->Table_Res_List_2_u.r);
                break;
        case AB_2:
                to->Table_Res_List_u.b = abb2_to_abb3(
                        from->Table_Res_List_2_u.b);
                break;
        case ID_2:
                to->Table_Res_List_u.i = uid2_to_uid3(
                        from->Table_Res_List_2_u.i);
		break;
        default:
                return;
        }
}

Table_Res *
tableres2_to_tableres3(r)
        Table_Res_2 *r;
{
        Table_Res *new;
	
	if (r==NULL) return((Table_Res *)NULL);
	new = (Table_Res *)ckalloc(sizeof(Table_Res));
        new->status = accstat2_to_accstat3(r->status);
        tablereslist2_to_tablereslist3(&(r->res), &(new->res));
        return(new);
}

Registration_Status
regstat2_to_regstat3(s)
	Registration_Status_2 s;
{
	switch(s) {
	case registered_2:
		return(registered);
	case failed_2:
		return(failed);
	case deregistered_2:
		return(deregistered);
	case confused_2:
		return(confused);
	default:
		return(failed);
	}
}

static Registration *
registration2_to_registration3(r)
	Registration_2 *r;
{
	Registration *new;

	if (r==NULL) return((Registration *)NULL);
	new = (Registration *)ckalloc(sizeof(Registration));
	new->target = buffer2_to_buffer3(r->target);
	new->prognum = r->prognum;
	new->versnum = r->versnum;
	new->procnum = r->procnum;
	new->next = NULL;
	new->pid = VOIDPID;
	return(new);
}

Registration *
reg2_to_reg3(l)
	Registration_2 *l;
{
	Registration *c;
	extern Registration *reg2_to_reg3();

	if (l==NULL) return((Registration *)NULL);
	c = registration2_to_registration3(l);
	c->next = reg2_to_reg3(l->next);
	return(c);
}

static int
acctype2_to_acctype3(t)
	int t;
{
	return(t);
}

static Access_Entry *
accentry2_to_accentry3(e)
	Access_Entry_2 *e;
{
	Access_Entry *new;

	if (e==NULL) return((Access_Entry *)NULL);
	new = make_access_entry(e->who, e->access_type);
	new->who = buffer2_to_buffer3(e->who);
	new->access_type = acctype2_to_acctype3(e->access_type);
	new->next = NULL;
	return(new);
}

Access_Entry *
acclist2_to_acclist3(l)
	Access_Entry_2 *l;
{
	Access_Entry *c;
	extern Access_Entry *acclist2_to_acclist3();

	if (l==NULL) return((Access_Entry *)NULL);
	c = accentry2_to_accentry3(l);
	c->next = acclist2_to_acclist3(l->next);
	return(c);
}

Access_Args *
accargs2_to_accargs3(a)
	Access_Args_2 *a;
{
	Access_Args *new;

	if (a==NULL) return((Access_Args *)NULL);
	new = (Access_Args *)ckalloc(sizeof(Access_Args));
	new->target = buffer2_to_buffer3(a->target);
	new->access_list = acclist2_to_acclist3(a->access_list);
	return(new);
}

Table_Status
tablestat2_to_tablestat3(s)
	Table_Status_2 s;
{
	switch(s) {
	case ok_2:
		return(ok);
	case duplicate_2:
		return(duplicate);
	case notable_2:
		return(notable);
	case denied_2:
		return(denied);
	case other_2:
		return(other);
	}
}
