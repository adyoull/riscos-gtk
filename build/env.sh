# Source this. Settings shared by the riscos-gtk build scripts.
# Adapted from riscos-warzone2100 build/env.sh (GPL version 2 or later; see LICENCES.md).
#
# Based on riscos-warzone2100's build/env.sh, with the toolchain taken from
# riscos-crossdev (a tagged release, never main):
#   RCD_DIR   a riscos-crossdev checkout at the tag .riscos-deps names (or the
#             container image's /opt/riscos-crossdev) with the
#             toolchain installed (make prebuilt; make devkit for the GL
#             test and !GTKGLTest). Default: ../riscos-crossdev.
#   SYSROOT   the libraries built here are installed into $SYSROOT$PREFIX
#             (= STAGE). PREFIX (/riscos-gtk) is what the libraries are
#             configured with, so that no build-machine path is compiled
#             into them; pkg-config adds SYSROOT back (PKG_CONFIG_SYSROOT_DIR).
#             At run time on RISC OS the !Run files point GLib/GTK at their
#             data with environment variables instead.
#   SRC       unpacked, patched sources.
#   DL        downloaded source tarballs (build/fetch-sources.sh).
# None of these may contain spaces (autoconf/libtool/meson can't cope).
REPO_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
: "${RCD_DIR:=$REPO_DIR/../riscos-crossdev}"
[ -f "$RCD_DIR/env.sh" ] || { echo "env.sh: no riscos-crossdev in RCD_DIR=$RCD_DIR" >&2; return 1 2>/dev/null || exit 1; }
. "$RCD_DIR/env.sh"
GCCSDK_ENV=$RISCOS_TOOLCHAIN
# TARGET=riscos (default) builds for RISC OS. TARGET=linuxarm builds the
# same libraries, from the same sources and patches, as ARM Linux code with
# the code generation RISC OS gets, for the tests under riscos-crossdev's
# qemu-arm-aligntrap (build/build-linuxarm.sh).
: "${TARGET:=riscos}"
case $TARGET in
  riscos)   SUFFIX= ;;
  linuxarm) SUFFIX=-linuxarm ;;
  *) echo "env.sh: TARGET must be riscos or linuxarm" >&2; return 1 2>/dev/null || exit 1;;
esac
: "${SYSROOT:=$REPO_DIR/sysroot$SUFFIX}"
PREFIX=/riscos-gtk
STAGE=$SYSROOT$PREFIX
: "${SRC:=$REPO_DIR/src$SUFFIX}"
: "${DL:=$REPO_DIR/dl}"
export TARGET REPO_DIR RCD_DIR GCCSDK_ENV SYSROOT PREFIX STAGE SRC DL
# The scripts ask git for the commit (VERSION files, the devkit, the
# release). In a container the checkout often belongs to another user
# (GitHub's actions/checkout, a mounted folder) and git then refuses with
# "dubious ownership"; trust this repository and riscos-crossdev's for the
# build's git commands only, without touching the user's git config.
if [ "$RISCOS_GTK_GIT_SAFE" != "$REPO_DIR:$RCD_DIR" ]; then
  _n=${GIT_CONFIG_COUNT:-0}
  for _d in "$REPO_DIR" "$RCD_DIR"; do
    export GIT_CONFIG_KEY_$_n=safe.directory GIT_CONFIG_VALUE_$_n="$_d"
    _n=$((_n + 1))
  done
  export GIT_CONFIG_COUNT=$_n RISCOS_GTK_GIT_SAFE="$REPO_DIR:$RCD_DIR"
  unset _n _d
fi
case "$STAGE|$SRC|$DL|$GCCSDK_ENV" in *" "*)
  echo "env.sh: STAGE, SRC, DL and the toolchain path must not contain spaces" >&2
  return 1 2>/dev/null || exit 1;;
esac
[ -x "$GCCSDK_ENV/bin/arm-riscos-gnueabihf-gcc" ] || {
  echo "env.sh: no toolchain in $GCCSDK_ENV: run 'make prebuilt' in $RCD_DIR" >&2
  return 1 2>/dev/null || exit 1; }

# riscos-crossdev 1.3 (UnixLib 5.0.3.2: LLONG_MIN fixed, getservbyname_r,
# eventfd safe with threads; static-only toolchain) or later is needed:
# harfbuzz won't compile with 5.0.3.1's LLONG_MIN. Stop early otherwise.
if grep -q 'define LLONG_MIN 0x8000000000000000LL' "$GCCSDK_ENV/arm-riscos-gnueabihf/include/limits.h" ||
   [ -e "$GCCSDK_ENV/arm-riscos-gnueabihf/lib/libunixlib.so" ]; then
  echo "env.sh: $GCCSDK_ENV is older than riscos-crossdev 1.3 (UnixLib 5.0.3.2," >&2
  echo "  static only): use riscos-crossdev v1.9 (make prebuilt there)" >&2
  return 1 2>/dev/null || exit 1
fi

# Which UnixLib the programs link, known by the library's sha256:
# riscos-crossdev 1.14's 5.0.3.11 (riscos-unixlib v5.0.3.11's code, built
# by crossdev with its .data alignment fix, so the same as 5.0.3.12);
# riscos-unixlib's own 5.0.3.12 release library (word-aligned .data),
# 5.0.3.11 and its rc10 (byte-aligned .data: refused below); crossdev
# 1.11's 5.0.3.7 (RC18 to GTKLibs -33); 1.9's 5.0.3.5. 1.4 to 1.8.x have
# 5.0.3.3, the first with __pthread_held_wait; 1.3 has 5.0.3.2.
case "$(sha256sum < "$GCCSDK_ENV/arm-riscos-gnueabihf/lib/libunixlib.a" | cut -d' ' -f1)" in
  df399f0418bf4406eda8c9d935fb67f1206ef67db300f3ffd300fd982d225e07)
    UNIXLIB_VERSION=5.0.3.11-crossdev1.14;;
  4e89b228fa050533445f8b33f49ca623d0cf29fe467b873337f1e834e746e623)
    UNIXLIB_VERSION=5.0.3.13-rc19-crossdev1.15-mwc2;;
  f8e76d36ce5495553153cb9e15c69084ad3938974288ababc34e90055226c6f4)
    UNIXLIB_VERSION=5.0.3.12;;
  4d1b3cc68cf906b66aa1a5cfe1f7321d39e0145336b454d7fbaa6df70e5a62a0)
    UNIXLIB_VERSION=5.0.3.11;;
  07713d5afb5a344066f77d5e4a97951db7a3d59103948ced4ec99cf61b1bd991)
    UNIXLIB_VERSION=5.0.3.11-rc10;;
  349503fc02f9e734a1dd6826da448ab270de6719a4541bba9036def226eefe4b)
    UNIXLIB_VERSION=5.0.3.7;;
  977e88ca3b93d3eb673fab8d9b74d2f5a273d4bab3832485862ad95ab3874f87|\
  30272fb8e7af90ddc0cae267fed56cb2051ce6a01b66413febe6091b0a3df6d2)
    UNIXLIB_VERSION=5.0.3.5;;
  *)
    if "$GCCSDK_ENV/bin/arm-riscos-gnueabihf-nm" "$GCCSDK_ENV/arm-riscos-gnueabihf/lib/libunixlib.a" 2>/dev/null |
         grep -q ' T __pthread_held_wait$'; then
      UNIXLIB_VERSION=5.0.3.3-or-later
    else
      UNIXLIB_VERSION=5.0.3.2
    fi;;
esac
export UNIXLIB_VERSION
# The fonts every package carries: DejaVu Sans, GTK's default face. Other
# fonts (serif, monospace, the user's) come from the system, through
# PackMan's FontConfig (UnixFC): gdk/riscos/gdkfontconfig-riscos.c
export DEJAVU_FACES="DejaVuSans.ttf DejaVuSans-Bold.ttf DejaVuSans-Oblique.ttf"
# riscos-crossdev 1.14 (UnixLib 5.0.3.11 with word-aligned .data; a
# static UnixLib in a dynamically linked program, as the releases are from
# RC18) is needed. RC19 on are built with it.
# RISCOS_GTK_MIXED=1 builds every library position-independent, to become
# a shared library in !GTKLibs (build/build-gtklibs.sh), and links the
# programs against them (build/mixed-cc, build/build-app.sh).
# riscos-unixlib 5.0.3.12's own library is let through too (a toolchain
# copy with that library and crt0.o/gcrt0.o with aligned .data), for test
# builds. 5.0.3.11 and rc10 as released, and 5.0.3.7, aren't: their
# _exist/_riscosify/_profile/_signal .data and crt0's are byte-aligned, so
# a link can leave UnixLib's start-up reading a word off a word boundary
# (abort before main on a Pi). Every link is also checked by
# tools/check-data-align.py (build-app.sh, build-tests.sh, build-gtklibs.sh).
# riscos-crossdev 1.15-mwc2 (a test toolchain, UnixLib 5.0.3.13-rc19:
# errno through __errno_location, as MWC worker cores need) is let through
# for test devkits (Strada's, 2026-12-03). Releases stay on 1.14: their
# shared libraries must load with released UnixLib 5.0.3.12, which has no
# __errno_location.
if [ "$TARGET" = riscos ] && [ "$UNIXLIB_VERSION" != 5.0.3.11-crossdev1.14 ] &&
   [ "$UNIXLIB_VERSION" != 5.0.3.12 ] &&
   [ "$UNIXLIB_VERSION" != 5.0.3.13-rc19-crossdev1.15-mwc2 ]; then
  echo "env.sh: $GCCSDK_ENV links UnixLib $UNIXLIB_VERSION; riscos-gtk needs riscos-crossdev 1.14's 5.0.3.11:" >&2
  echo "  use riscos-crossdev v1.14 (make prebuilt there, into an empty toolchain/env)" >&2
  return 1 2>/dev/null || exit 1
fi

export BUILD=$(gcc -dumpmachine)
if [ "$TARGET" = riscos ]; then
  export HOST=arm-riscos-gnueabihf TCBIN=$GCCSDK_ENV/bin MESON_SYSTEM=riscos CMAKE_SYSTEM=GNU
  # As riscos-warzone2100 / riscos-mesa (Pi 4 benchmarked).
  # -fstack-clash-protection is REQUIRED (ARMEABISupport's stack guard page).
  # -ffile-prefix-map keeps this machine's paths out of __FILE__ and debug
  # info: the repository's, and SRC's and SYSROOT's when they're elsewhere
  # (headers such as GLib's gobjectnotifyqueue.c are included from SYSROOT).
  # The last matching map wins, so the more specific ones come last.
  export RO_CFLAGS="-O3 -mtune=cortex-a72 -mfpu=$FPU -mfloat-abi=hard -fstack-clash-protection -ffile-prefix-map=$REPO_DIR=/riscos-gtk-src -ffile-prefix-map=$SRC=/riscos-gtk-src/src -ffile-prefix-map=$SYSROOT=/riscos-gtk-src/sysroot"
else
  export HOST=arm-linux-gnueabihf TCBIN=/usr/bin MESON_SYSTEM=linux CMAKE_SYSTEM=Linux
  # Cortex-A8/VFPv3 and no unaligned accesses, as on RISC OS; -g for gdb.
  export RO_CFLAGS="-O2 -g -mcpu=cortex-a8 -mfpu=vfpv3 -mfloat-abi=hard -mno-unaligned-access -fstack-clash-protection -ffile-prefix-map=$REPO_DIR=/riscos-gtk-src"
fi
export CC=$HOST-gcc CXX=$HOST-g++ AR=$HOST-ar RANLIB=$HOST-ranlib STRIP=$HOST-strip
[ "${RISCOS_GTK_MIXED:-}" = 1 ] && RO_CFLAGS="$RO_CFLAGS -fPIC"
export CFLAGS="$RO_CFLAGS" CXXFLAGS="$RO_CFLAGS"
# mixed builds: programs linked against the shared GTK stack (build/mixed-cc)
if [ "${RISCOS_GTK_MIXED:-}" = 1 ] && [ "$TARGET" = riscos ]; then
  export CC="$REPO_DIR/build/mixed-cc gcc" CXX="$REPO_DIR/build/mixed-cc g++"
fi
export CPPFLAGS="-I$STAGE/include" LDFLAGS="-L$STAGE/lib"
export PKG_CONFIG_LIBDIR="$STAGE/lib/pkgconfig:$STAGE/share/pkgconfig"
export PKG_CONFIG_SYSROOT_DIR=$SYSROOT
mkdir -p "$STAGE/lib/pkgconfig" "$STAGE/include" "$SRC" "$DL"

# configure scripts older than 2018 don't know "riscos": give them a current
# config.sub/config.guess (from the host's automake).
fresh_config_sub() {   # dir
  local d=$1 f
  for f in config.sub config.guess; do
    find "$d" -name $f -exec cp "$(ls /usr/share/automake-*/$f | tail -1)" {} \;
  done
}

# GLib's meson options, shared by build-deps.sh (RISC OS) and
# build-linuxarm.sh (the qemu test build). No subprojects are downloaded.
export GLIB_MESON_OPTS="--wrap-mode=nofallback -Dselinux=disabled -Dxattr=false \
 -Dman-pages=disabled -Ddtrace=false -Dsystemtap=false -Dsysprof=disabled \
 -Ddocumentation=false -Dtests=false -Dinstalled_tests=false -Dnls=disabled \
 -Dlibelf=disabled -Dintrospection=disabled -Dglib_debug=disabled"

# security_patches DIR: Ubuntu's security fixes for a library we build from
# its original tarball (patches/security/<DIR's name>.diff, made from
# Ubuntu's debian/patches by tools/mksecuritypatch.sh; see
# patches/security/README.md), applied right after unpacking, before any
# RISC OS patch.
security_patches() {
  local f="$REPO_DIR/patches/security/$(basename "$1").diff"
  if [ -f "$f" ]; then
    patch -d "$1" -p1 -s < "$f"
  fi
}
