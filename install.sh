#!/bin/sh
# CheckIt for Linux 0.4 installer.   sh install.sh [install|upgrade|uninstall]
# Never overwrites an existing /usr/local/etc/checkit.conf.  DESTDIR=/tmp/stage stages an install.
set -e
DESTDIR=${DESTDIR:-}
ACTION=${1:-install}
HERE=`CDPATH= cd -- "\`dirname -- "$0"\`" && pwd`
BINDIR="$DESTDIR/usr/local/bin"
ETCDIR="$DESTDIR/usr/local/etc"
DOCDIR="$DESTDIR/usr/local/share/doc/checkit-linux"
CONF="$ETCDIR/checkit.conf"

case "$ACTION" in
install|upgrade)
    test -f "$HERE/checkit-linux" || { echo "Missing $HERE/checkit-linux" >&2; exit 1; }
    mkdir -p "$BINDIR" "$ETCDIR" "$DOCDIR"
    cp "$HERE/checkit-linux" "$BINDIR/checkit-linux.new"
    chmod 755 "$BINDIR/checkit-linux.new"
    mv "$BINDIR/checkit-linux.new" "$BINDIR/checkit-linux"
    rm -f "$BINDIR/checkit"
    ln -s checkit-linux "$BINDIR/checkit"
    for f in README.md LICENSE LICENSE-DHRYSTONE LICENSE-WHETSTONE; do
        test -f "$HERE/$f" && cp "$HERE/$f" "$DOCDIR/$f"
    done
    if [ -f "$CONF" ]; then
        echo "Kept existing $CONF"
    else
        cat > "$CONF" <<'EOF'
# CheckIt for Linux configuration.
# dhry_scale / whet_scale convert this Linux build's raw numbers into DOS-CheckIt-equivalent units.
# Derive them from a machine you have run under both:   scale = DOS result / raw Linux result.
# These first values come from one ThinkPad 755C (DX4-75) and are provisional.
dhry_scale = 0.5838
whet_scale = 0.7468
vid_scale = 1.0000
disk_scale = 1.0000
baseline = IBM PC-XT

# ref NAME | Dhrystones | Whetstone K | video cps | disk K/s | avg seek ms | track seek ms
ref IBM PC-XT | 344 | 6.6 | 5000 | 85.0 | 87.0 | 21.0
EOF
        echo "Created $CONF"
    fi
    echo "Installed $BINDIR/checkit-linux  (also runnable as: checkit)"
    echo "Try:  checkit-linux --selftest   then   checkit"
    ;;
uninstall)
    rm -f "$BINDIR/checkit" "$BINDIR/checkit-linux"
    echo "Removed the program.  $CONF was left in place."
    ;;
*)
    echo "Usage: sh install.sh [install|upgrade|uninstall]" >&2
    exit 2
    ;;
esac
