/* str2prim.c - octet string to presentation element */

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
#include <stdlib.h>
#include <strings.h>
#include "psap.h"

PE
str2prim (char *s, int len, PElementClass class, PElementID id) {
	PE	    pe;

	if ((pe = pe_alloc (class, PE_FORM_PRIM, id)) == NULLPE)
		return NULLPE;

	if (len && (pe -> pe_prim = PEDalloc (pe -> pe_len = len)) == NULLPED) {
		pe_free (pe);
		return NULLPE;
	}

	if (s)
		PEDcpy (s, pe -> pe_prim, len);

	return pe;
}
