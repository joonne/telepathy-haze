#!/bin/sh
# The generated property info marks a property as emitting
# PropertiesChanged as its EmitsChangedSignal annotation says.
set -e
srcdir=${srcdir:-.}
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
mkdir -p "$out/_gen"
${PYTHON:-python3} "$srcdir/../tools/glib-ginterface-gen.py" \
    --filename="$out/_gen/svc" --signal-marshal-prefix=_check \
    --allow-unstable "$srcdir/emits-changed.xml" Check_Svc_

fails=0
check () {
    if grep -F "/* $1 */" "$out/_gen/svc.c" | grep -qF "$2"; then
        echo "ok - $3"
    else
        echo "not ok - $3"
        fails=1
    fi
}

check Announced TP_DBUS_PROPERTIES_MIXIN_FLAG_EMITS_CHANGED \
    "an interface's annotation marks its properties as emitting changes"
check_not () {
    if grep -F "/* $1 */" "$out/_gen/svc.c" | grep -qF "$2"; then
        echo "not ok - $3"
        fails=1
    else
        echo "ok - $3"
    fi
}

check_not Quiet EMITS_ \
    "a property's own annotation comes before its interface's"
check Invalidated TP_DBUS_PROPERTIES_MIXIN_FLAG_EMITS_INVALIDATED \
    "a property can be announced as invalidated"

exit $fails
