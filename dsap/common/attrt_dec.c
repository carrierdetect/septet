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
#include "quipu/syntaxes.h"
AttributeType AttrT_decode_aux (OID oid);


extern LLog * log_dsap;

#ifdef AttrT_decode
#undef AttrT_decode
#endif

AttributeType AttrT_decode_aux (OID oid) {
	AttributeType x;

	if (oid == NULLOID) {
		LLOG (log_dsap,LLOG_EXCEPTIONS,("Null oid to decode"));
		return NULLTABLE_ATTR;
	}

	if ((x = oid2attr (oid)) == NULLTABLE_ATTR) {
		if ((x = AttrT_new (sprintoid(oid))) == NULLTABLE_ATTR) {
			LLOG (log_dsap,LLOG_EXCEPTIONS,("Unknown attribute type oid %s",sprintoid(oid)));
			return NULLTABLE_ATTR;
		}
	}

	return x;
}
