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

RDN  rdn_comp_new (AttributeType at, AttributeValue av)
{
	RDN ptr;
	ptr = rdn_comp_alloc ();
	bzero ((char *)ptr, sizeof (*ptr));
	ptr->rdn_at = at;
	if (av)
		AttrV_cpy_aux (av,&ptr->rdn_av);
	ptr->rdn_next = NULLRDN;
	return (ptr);
}
