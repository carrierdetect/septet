#!/bin/sh
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
# Regenerate ISODE's per-directory `make` wrappers for Plan 9.
#
# Each of the 27 module directories ships a wrapper that hunts for make in
# /bin/make, /usr/bin/make or /usr/ccs/bin/make, and carries no #! line at
# all. On Plan 9 the binary is /bin/ape/make and a script without #! will
# not exec. This rewrites every wrapper, keeping its own MODULE= and
# TOPDIR= arguments, which differ per directory.
#
# Run it with the ISODE tree's top directory as the only argument.
set -e
top=${1:?usage: mkwrappers.sh /path/to/isode-8.0}
# Take everything after `exec $M`, not from MODULE= onwards: 15 of the 27
# wrappers have no MODULE= at all (h, pepy, pepsy, support, quipu, dsap and
# others), and extracting from that keyword leaves them with no arguments.
# They then run make with no -f, so config/CONFIG.make is never read, INCDIR
# is undefined, and h/Makefile's `$(INCDIR)$(TARGET):` collapses to a bare
# colon -- reported as a syntax error on the file's last logical line, which
# says nothing about the cause.
for f in "$top"/*/make; do
	args=$(sed -n 's|^exec \$M ||p' "$f")
	[ -n "$args" ] || continue
	printf '#!/bin/ape/sh\n# Plan 9: APE make lives in /bin/ape.\nexec /bin/ape/make %s\n' "$args" > "$f"
	chmod +x "$f"
done
printf '#!/bin/ape/sh\n# Plan 9: APE make lives in /bin/ape.\nexec /bin/ape/make TOPDIR= -f config/CONFIG.make -f Makefile ${1+"$@"}\n' > "$top/make"
chmod +x "$top/make"
