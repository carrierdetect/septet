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
#include "quipu/name.h"

void dn_comp_free (DN dn)
{
	rdn_free (dn->dn_rdn);
	free ((char *) dn);
}

void dn_free (DN dn)
{
	DN eptr;
	DN next;
	for (eptr = dn; eptr != NULLDN; eptr=next) {
		next = eptr->dn_parent;
		dn_comp_free (eptr);
	}
}
