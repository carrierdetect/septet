/* abandon.h - */

/*
 *                                NOTICE
 *
 *    Acquisition, use, and distribution of this module and related
 *    materials are subject to the restrictions of a license agreement.
 *    Consult the Preface in the User's Manual for the full terms of
 *    this agreement.
 *
 */


#ifndef QUIPUABANDON
#define QUIPUABANDON

#include "quipu/ds_error.h"
#include "quipu/dap.h"

struct ds_abandon_arg {
	int aba_invokeid;
};

int dap_abandon (int ad, int *id, struct ds_abandon_arg *arg, struct DSError *error);
int abandon_arg_dup (struct ds_abandon_arg *src, struct ds_abandon_arg *tgt);

#endif
