/* template.c - your comments here */

/*
 *				  NOTICE
 *
 *    Acquisition, use, and distribution of this module and related
 *    materials are subject to the restrictions of a license agreement.
 *    Consult the Preface in the User's Manual for the full terms of
 *    this agreement.
 *
 */


#include <stdio.h>
#include "util.h"
#include "namelist.h"
#include "quipu/util.h"

void addToList(struct namelist **lp, char *str) {
	for (; *lp != NULLLIST; lp = &(*lp)->next) {};
	*lp = list_alloc();
	(*lp)->name = copy_string(str);
	(*lp)->next = NULLLIST;
}
