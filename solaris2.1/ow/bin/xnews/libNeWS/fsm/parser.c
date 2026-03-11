#include <stdio.h>

#include "tables.h"

extern char *malloc();

enum type {integer_type, float_type, string_type, name_type, array_type};

struct object {
  enum type type;
  int ivalue;
  float fvalue;
  char *value;
  unsigned short start;
  unsigned short length;
};

struct object new_integer();
struct object new_float();
struct object new_string();
struct object new_name();
struct object new_array();

void got_object();
void print_object();

#define SBUFFER 20480

char buffer[SBUFFER];
int array_start;
int state;
int currenti;
int lasti;
int hwm;

int pos = 0;
int line = 1;

main ()
{
	int ch, ach;
	int move, action;
	int count;
	int len;
	int temp;
	float tempf;
	struct object ob;

	hwm = 0;
	pos = 0;
	line = 1;

	array_start = currenti = lasti = 0;

	while (1) {

		if (currenti >= SBUFFER) {
			printf("buffer overflow %d %d\n",line,pos);
			exit(1);
		}

		if (currenti > hwm) hwm = currenti;

		ch = getc(stdin);

		if (ch == '\n') {
			line++;
			pos = 0;
		} else {
			pos++;
		}

		if (ch == EOF)
			ach = chEOF;
		else if (ch >= 128)
			ach = chMAGIC;
		else
			ach = ch;

		move = moves[state][ach];
		action = actions[state][ach];

		switch (action) {
		case 0:
			break;
		case 1:
			if (array_start > 0) {
				printf("syntaxerror - EOF %d %d\n",line,pos);
				exit(1);
			}

			printf("hwm = %5d\n",hwm);
			exit(0);
			break;
		case 2:
			buffer[currenti++] = ch;
			ob = new_name(buffer+lasti,currenti-lasti);
			currenti = lasti;
			got_object(ob);
			break;
		case 3:
			buffer[currenti++] = ch;
			break;
		case 4:
			ob = new_name(buffer+lasti,currenti-lasti);
			currenti = lasti;
			got_object(ob);
			break;
		case 5:
			ungetc(ch,stdin);
			ob = new_name(buffer+lasti,currenti-lasti);
			currenti = lasti;
			got_object(ob);
			break;
		case 6:
			count = 0;
			break;
		case 7:
			printf("syntaxerror - '%c'\n",ch);
			break;
		case 8:
			buffer[currenti++] = ch;
			count++;
			break;
		case 9:
			if (count > 0) {
				count--;
				buffer[currenti++] = ch;
			} else {
				move = 0;
				ob = new_string(buffer+lasti,currenti-lasti);
				currenti = lasti;
				got_object(ob);
			}
			break;
		case 10:
			break;
		case 11:
			switch (ch) {
				case 'b':
					buffer[currenti++] = 8; /* BS */
					break;
				case 'f':
					buffer[currenti++] = 12; /* FF */
					break;
				case 'n':
					buffer[currenti++] = 10; /* LF */
					break;
				case 'r':
					buffer[currenti++] = 13; /* CR */
					break;
				case 't':
					buffer[currenti++] = 9; /* TAB */
					break;
				default:
					buffer[currenti++] = ch;
					break;
			}
			break;
		case 12:
			ungetc(ch,stdin);
			len = state-4;
			buffer[currenti] = 0;
			sscanf(buffer+currenti-len,"%o",&temp);
			currenti -= len;
			buffer[currenti++] = temp;
			break;
		case 13:
			len = state-4;
			buffer[currenti] = 0;
			sscanf(buffer+currenti-len,"%o",&temp);
			currenti -= len;
			buffer[currenti++] = temp;
			break;
		case 14:
			buffer[currenti++] = ch;
			buffer[currenti] = 0;
			sscanf(buffer+currenti-3,"%o",&temp);
			currenti -= 3;
			buffer[currenti++] = temp;
			break;
		case 15:
			ob = new_string(buffer+lasti,currenti-lasti);
			currenti = lasti;
			got_object(ob);
			break;
		case 16:
			buffer[currenti++] = ch;
			buffer[currenti] = 0;
			sscanf(buffer+currenti-2,"%x",&temp);
			currenti -= 2;
			buffer[currenti++] = temp;
			break;
		case 17:
			ungetc(ch,stdin);
			buffer[currenti++] = '0';
			buffer[currenti] = 0;
			sscanf(buffer+currenti-2,"%x",&temp);
			currenti -= 2;
			buffer[currenti++] = temp;
			break;
		case 18:
			*((int *)(buffer+currenti)) = array_start;
			currenti += sizeof(array_start);
			array_start = currenti;
			lasti = currenti;
			break;
		case 19:
			if (array_start > 0) {
				ob = new_array(buffer+array_start,
					currenti-array_start);
				lasti = currenti =
					(array_start - sizeof(array_start));
				array_start = *((int *)(buffer+currenti));
				got_object(ob);
			} else {
				printf("syntaxerror - }\n");
			}
			break;
		case 20:
			ungetc(ch,stdin);
			break;
		case 23:
			buffer[currenti] = 0;
			sscanf(buffer+lasti,"%d",&temp);
			ob = new_integer(temp);
			currenti = lasti;
			got_object(ob);
			break;
		case 24:
			buffer[currenti] = 0;
			sscanf(buffer+lasti,"%f",&tempf);
			ob = new_float(tempf);
			currenti = lasti;
			got_object(ob);
			break;
		case 25:
			ob = new_integer(0);
			currenti = lasti;
			got_object(ob);
			break;
		case 26:
			ungetc(ch,stdin);
			buffer[currenti] = 0;
			sscanf(buffer+lasti,"%d",&temp);
			ob = new_integer(temp);
			currenti = lasti;
			got_object(ob);
			break;
		case 27:
			ungetc(ch,stdin);
			sscanf(buffer+lasti,"%f",&tempf);
			ob = new_float(tempf);
			currenti = lasti;
			got_object(ob);
			break;
		case 28:
			ungetc(ch,stdin);
			ob = new_integer(0);
			currenti = lasti;
			got_object(ob);
			break;
		default:
			printf("unimplemented action %d %d %d\n",action,line,pos);
			exit(1);
		}

		state = move;
	}
}

struct object new_string(start,len)
	void *start;
	int len;
{
	struct object ob;

	ob.type = string_type;
	ob.value = malloc(len);
	ob.start = 0;
	ob.length = len;

	bcopy(start,ob.value,len);

	return ob;
}

struct object new_name(start,len)
	void *start;
	int len;
{
	struct object ob;

	ob.type = name_type;
	ob.value = malloc(len);
	ob.start = 0;
	ob.length = len;

	bcopy(start,ob.value,len);

	return ob;
}

struct object new_array(start,len)
	void *start;
	int len;
{
	struct object ob;

	ob.type = array_type;
	ob.value = malloc(len);
	ob.start = 0;
	ob.length = len / sizeof(ob);

	bcopy(start,ob.value,len);

	return ob;
}

struct object new_integer(i)
	int i;
{
	struct object ob;

	ob.type = integer_type;
	ob.ivalue = i;

	return ob;
}

struct object new_float(f)
	float f;
{
	struct object ob;

	ob.type = float_type;
	ob.fvalue = f;

	return ob;
}

void got_object(ob)
	struct object ob;
{
	if (array_start > 0) {
		*((struct object *)(buffer+currenti)) = ob;
		currenti += sizeof(ob);
		lasti = currenti;
	} else {
		print_object(ob);
	}
}

void print_object(ob)
	struct object ob;
{
	char temp[1024];

	switch (ob.type) {
	case integer_type:
		printf("integer = %d\n",ob.ivalue);
		break;
	case float_type:
		printf("float = %20.10f\n",ob.fvalue);
		break;
	case string_type:
		bcopy(ob.value,temp,ob.length);
		temp[ob.length] = 0;
		printf("string = '%s'\n",temp);
		break;
	case name_type:
		bcopy(ob.value,temp,ob.length);
		temp[ob.length] = 0;
		printf("name = '%s'\n",temp);
		break;
	case array_type:
		printf("array = { %d }\n",ob.length);
		break;
	}
}
