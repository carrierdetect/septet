/* set_addon.c - add member to end of a set */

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
#include "psap.h"

int set_addon (PE pe, PE last, PE new) {
	if (pe == NULLPE)
		return NOTOK;
	if (last == NULLPE)
		return set_add (pe, new);
	new -> pe_offset = pe -> pe_cardinal++;
	last -> pe_next = new;

	return OK;
}
