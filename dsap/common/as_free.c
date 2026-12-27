/*
 *                                NOTICE
 *
 *    Acquisition, use, and distribution of this module and related
 *    materials are subject to the restrictions of a license agreement.
 *    Consult the Preface in the User's Manual for the full terms of
 *    this agreement.
 *
 */

#include "quipu/util.h"
#include "quipu/attrvalue.h"

void as_comp_free (Attr_Sequence as) {
	avs_free (as->attr_value);
	free ((char *) as);
}

void as_free (Attr_Sequence as) {
	Attr_Sequence eptr;
	Attr_Sequence next;

	for(eptr = as; eptr != NULLATTR; eptr = next) {
		next = eptr->attr_link;
		as_comp_free (eptr);
	}
}
