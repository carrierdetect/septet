/* oid2aei.c - application entity titles -- OID to AE info  */

/*
 *				  NOTICE
 *
 *    Acquisition, use, and distribution of this module and related
 *    materials are subject to the restrictions of a license agreement.
 *    Consult the Preface in the User's Manual for the full terms of
 *    this agreement.
 *
 */


#include <strings.h>
#include "psap.h"
#include "isoaddrs.h"

AEI	oid2aei (OID oid) {
	static AEInfo aeinfo;
	AEI	    aei = &aeinfo;
	static PE pe = NULLPE;

	if (pe)
		pe_free (pe);
	bzero ((char *) aei, sizeof *aei);
	aei -> aei_ap_title = pe = obj2prim (oid, PE_CLASS_UNIV, PE_PRIM_OID);
	return aei;
}
