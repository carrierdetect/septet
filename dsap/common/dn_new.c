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

DN  dn_comp_new (RDN rdn) {
	DN ptr;
	ptr = dn_comp_alloc ();
	dn_comp_fill (ptr,rdn);
	ptr->dn_parent = NULLDN;
	return (ptr);
}
