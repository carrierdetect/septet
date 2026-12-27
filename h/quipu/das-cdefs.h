/*
 *				  NOTICE
 *
 *    Acquisition, use, and distribution of this module and related
 *    materials are subject to the restrictions of a license agreement.
 *    Consult the Preface in the User's Manual for the full terms of
 *    this agreement.
 *
 */

#ifdef PEPYPATH

#include "quipu/util.h"
#include "quipu/entry.h"
#include "quipu/common.h"
#include "quipu/bind.h"

#else

#include <isode/quipu/util.h>
#include <isode/quipu/entry.h>
#include <isode/quipu/common.h>
#include <isode/quipu/bind.h>

#endif

char * int2strb_alloc (int n, int len);
