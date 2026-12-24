#!/bin/sh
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
for f in "$top"/*/make; do
	args=$(grep -o 'MODULE=.*' "$f") || continue
	printf '#!/bin/ape/sh\n# Plan 9: APE make lives in /bin/ape.\nexec /bin/ape/make %s\n' "$args" > "$f"
	chmod +x "$f"
done
printf '#!/bin/ape/sh\n# Plan 9: APE make lives in /bin/ape.\nexec /bin/ape/make TOPDIR= -f config/CONFIG.make -f Makefile ${1+"$@"}\n' > "$top/make"
chmod +x "$top/make"
