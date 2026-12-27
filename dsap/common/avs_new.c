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
static void avs_comp_fill (AV_Sequence ptr, AttributeValue pe);


void avs_comp_fill (AV_Sequence ptr, AttributeValue pe)
{
	ptr->avseq_av.av_struct = pe->av_struct;
	ptr->avseq_av.av_syntax = pe->av_syntax;
}

AV_Sequence avs_comp_new (AttributeValue pe) {
	AV_Sequence ptr;
	ptr = avs_comp_alloc ();
	avs_comp_fill (ptr,pe);
	free ((char *)pe);
	ptr->avseq_next = NULLAV;
	return (ptr);
}
