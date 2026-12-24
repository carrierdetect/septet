#!/bin/sh
# Give ISODE's shell scripts a #! line.
#
# Every script in the tree opens with `: run this script through /bin/sh`
# and no #!, which Unix shells tolerate because a failed exec falls back to
# running the file as a shell script. Plan 9 does not: exec fails outright,
# and make reports `Cannot load ../util/make-lib.sh`.
#
# Run it with the ISODE tree's top directory as the only argument. It is
# idempotent.
set -e
top=${1:?usage: addshebangs.sh /path/to/isode-8.0}
find "$top" -name '*.sh' -print | while read f; do
	case $(sed 1q "$f") in
	'#!'*)	continue ;;
	esac
	{ echo '#!/bin/ape/sh'; cat "$f"; } > "$f.p9tmp"
	mv "$f.p9tmp" "$f"
	chmod +x "$f"
done
