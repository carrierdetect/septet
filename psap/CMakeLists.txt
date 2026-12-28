# psap/CMakeLists.txt - libpsap.a, the presentation service and ASN.1 runtime
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# This is the one the ASN.1 compilers themselves link against, so it has to
# build before pepsy, pepy and rosy rather than after them.

septet_library(psap
	LINK compat
	SOURCES
		addr2ref.c bit2prim.c bitstr2strb.c bit_ops.c dg2ps.c
		fdx2ps.c flag2prim.c gtime.c int2strb.c isobject.c
		num2prim.c obj2prim.c objectbyname.c objectbyoid.c
		ode2oid.c oid_cmp.c oid_cpy.c oid_free.c oid2ode.c
		pe2pl.c pe2ps.c pe2qb_f.c pe2ssdu.c pe2text.c pe2uvec.c
		pe_alloc.c pe_cmp.c pe_cpy.c pe_error.c pe_expunge.c
		pe_extract.c pe_free.c pe_pullup.c
		pl2pe.c pl_tables.c
		prim2bit.c prim2flag.c prim2num.c prim2oid.c prim2qb.c
		prim2real.c prim2set.c prim2str.c prim2time.c
		ps2pe.c ps_alloc.c ps_error.c ps_flush.c ps_free.c
		ps_get_abs.c ps_io.c ps_prime.c
		qb2pe.c qb2prim.c qb2str.c qb_free.c qb_pullup.c
		qbuf2pe.c qbuf2pe_f.c qbuf2ps.c
		real2prim.c
		seq_add.c seq_addon.c seq_del.c seq_find.c
		set_add.c set_addon.c set_del.c set_find.c
		sprintoid.c sprintref.c ssdu2pe.c std2ps.c
		str2oid.c str2pe.c str2prim.c str2ps.c str2qb.c
		strb2bitstr.c strb2int.c
		time2prim.c time2str.c tm2ut.c ts2ps.c ut2tm.c uvec2ps.c)
