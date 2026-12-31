# dsap/common/CMakeLists.txt - the DUA/DSA support library
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# The half of libdsap that is not protocol: distinguished-name and attribute
# handling, the attribute syntax table, the cache, and the tailoring that reads
# dsaptailor and the oidtables.
#
# Its 112 sources are ISODE's CFILES exactly. Three more sit in the directory
# and are not built: test.c and testavl.c are test drivers, and attrt_free.c is
# the one member of the attrt_* family that nothing calls -- it was never in
# CFILES, so it has not been compiled since 1992 and is not asked to be now.
#
# The attribute syntax handlers here are where a later X.500 edition would be
# felt first: each syntax carries hand-written compare, copy and print
# functions, where 1993 onwards expects matching rules as first-class objects
# keyed by OID.

septet_library(dsapcommon
	LINK x500as pepsy
	NOT_IN_LIBRARY attrt_free.c test.c testavl.c
	SOURCES
		acl.c attrv.c ca.c dn_seq.c ds_error.c dsa_info.c entryinfo.c filter.c
		oid.c oid2.c oidseq.c oc.c parse_error.c pe.c picture.c psap.c
		tree_struct.c util.c correlate.c std_sntx.c quipu_sntx.c file_print.c
		file_enc.c file_cpy.c file_str.c attrt_cmp.c attrt_dec.c attrt_new.c
		attrt_cpy.c attrt_print.c as_cmp.c as_cpy.c as_del.c as_merge.c as_new.c
		as_free.c as_find.c as_print.c as_str.c avs_cmp.c avs_cpy.c avs_del.c
		avs_merge.c avs_new.c avs_free.c avs_print.c avs_str.c dn_cmp.c dn_cpy.c
		dn_append.c dn_free.c dn_print.c dn_str.c dn_new.c rdn_cmp.c rdn_cpy.c
		rdn_new.c rdn_free.c rdn_print.c rdn_str.c rdn_merge.c time.c integer.c
		boolean.c string.c mailbox.c fax.c post.c telex.c teletex.c pdm.c guide.c
		soundex.c conf.c sys_tai.c sys_init.c tai_init.c tai_args.c certificate.c
		cpair.c protected.c cache.c entry.c parse.c ufn_aet.c ufn_parse.c
		aetufn.c aetdap.c nrs_info.c inherit.c audio.c cstrings.c service.c
		security.c cilist.c policy.c ds_ext.c ap.c turbo_avl.c turbo_index.c
		attribute.c docstore.c qos.c attr_sntx.c photo_dec.c photo_build.c
		photo_util.c photo_stub.c dsa_control.c osisec-int.c searchacl.c
		authpolicy.c)

# ISODE compiles this directory with -DPEPYPATH so that h/quipu/syntaxes.h
# takes the in-tree spelling of the generated headers. x500as carries both the
# definition and the include paths along the link.
