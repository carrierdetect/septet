# dsap/net/CMakeLists.txt - the DAP and DSP protocol machinery
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# The protocol half of libdsap: the ROSE-based plumbing that carries the eight
# DAP operations and the DSP chained forms over the stack below.
#
#   dsap*.c   the provider: bind, unbind, invoke, result, error, reject,
#             abort, wait -- generic over both application contexts
#   dap*.c    the DUA-side stubs, one per operation
#   ds_types.c, plog.c  the type registry and the protocol log
#
# Both application contexts are driven from the same provider, which is why
# adding DISP or DOP later is less work here than anywhere else: the operation
# tables are data, and dsapcontexts.c is where they are declared.

septet_library(dsapnet
	LINK x500as pepsy
	SOURCES
		dsapbind1.c dsapbind2.c dsapcontexts.c dsapunbind1.c dsapunbind2.c
		dsapwait.c dsapinvoke.c dsapresult.c dsaperror.c dsapreject.c dsapabort.c
		dsaprovider.c dsaplose.c dapwait.c dapbind.c dapunbind.c dapabandon.c
		dapaddent.c dapcompare.c dapinvoke.c daplist.c dapmodent.c dapmodrdn.c
		dapread.c daprement.c dapsearch.c daplose.c daprovider.c ds_types.c
		plog.c)
