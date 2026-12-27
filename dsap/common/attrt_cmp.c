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
static int AttrT_cmp_old (AttributeType x, AttributeType y);


#ifdef AttrT_cmp
#undef AttrT_cmp
#endif

int AttrT_cmp_old (AttributeType x, AttributeType y) {
	if ( x == NULLAttrT )
		return (y ? -1 : 0);
	if ( y == NULLAttrT )
		return (1);
	if (x == y)
		return (0);
	return (x > y) ? 1 : -1;
}
