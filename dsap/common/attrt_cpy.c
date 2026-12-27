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
#include "quipu/malloc.h"


/* Could turn this all into a macro ! */

#ifdef AttrT_cpy
#undef AttrT_cpy
#endif

AttributeType AttrT_cpy (AttributeType x);

AttributeType AttrT_cpy (AttributeType x) {
	return x;
}
