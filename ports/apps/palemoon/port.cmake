# Pale Moon ("Old Moon") on the UXP platform, with the build system of UXP
# (configure and make). See README.md in this directory.
#
# The submodule src is the Pale Moon application; its submodule
# src/platform is UXP. Both have the changes for Windows NT 3.x (the
# compiler type MOZ_NT3_SDK in the build system, #ifdef __NT31_SDK__ in the
# sources) and the branding directory palemoon/branding/oldmoon: the name
# Pale Moon is not permitted for builds that are not official.
#
# Settings and why:
#   --target=<cpu>-mingw32      the name of the build system for Windows;
#                               the compilers have the target of the toolchain
#   -DSTRICT             distinct handle types in the SDK headers, as later
#                        SDK versions have them by default
#   --disable-ion        no JIT compiler: the x86 one needs SSE2, the MIPS
#                        one needs MIPS32 instructions
#   the other --disable options: parts that need a system interface which
#                        Windows NT 3.x does not have (accessibility, WebRTC,
#                        plug-ins, sandbox, Media Foundation), and the helper
#                        programs for updates and crash reports
#   MAKENSISU=           not the installer of the application sources, which
#                        needs plug-ins and system functions that this
#                        system does not have; installer/oldmoon.nsi is the
#                        installer of the port
#   -mcmodel=large (PowerPC only)  xul.dll has far more global symbols than
#                        the 64 KB TOC of a PowerPC image can address; the
#                        large code model addresses this module's own
#                        globals directly instead of through the TOC.
#
# The build host needs autoconf 2.13 (the build system of UXP uses this
# version), yasm, zip and a C and C++ compiler for the host. With
# CMAKE_C_COMPILER_LAUNCHER (ccache) the build system of UXP gets its option
# --with-ccache.
nt31_port_source(palemoon_source apps/palemoon)
if(NOT EXISTS ${palemoon_source}/platform/configure.py)
  message(FATAL_ERROR
    "The platform of Pale Moon (UXP) is not there. Run in ports/apps/palemoon/src:\n"
    "  git submodule update --init --depth 1 platform")
endif()
nt31_require_port(nsis)
nt31_require_port(libffi)
nt31_require_port(zlib)
nt31_require_port(bzip2)
find_program(NT31_AUTOCONF213 NAMES autoconf2.13 autoconf-2.13 autoconf213 HINTS /opt/autoconf213/bin
  DOC "autoconf 2.13, for the build system of UXP")
if(NOT NT31_AUTOCONF213)
  message(FATAL_ERROR "The port palemoon needs autoconf 2.13 (set NT31_AUTOCONF213)")
endif()

# -Wno-ignored-attributes: on MIPS each __stdcall gives a warning.
# -mcmodel=large on PowerPC: xul.dll has more global symbols than the 64 KB
# TOC of a PowerPC image can address (see the note at the top of this file).
set(palemoon_flags "--target=${NT31_TRIPLE} -fms-runtime-lib=dll -DSTRICT -Wno-ignored-attributes -I${NT31_WINAPI_INCLUDE}")
if(NT31_TARGET STREQUAL "powerpcle")
  set(palemoon_flags "${palemoon_flags} -mcmodel=large")
endif()
set(palemoon_env ${CMAKE_COMMAND} -E env
  "PATH=${NT31_SDK}/bin:$ENV{PATH}"
  AUTOCONF=${NT31_AUTOCONF213}
  "CC=clang ${palemoon_flags}" "CXX=clang++ ${palemoon_flags}"
  HOST_CC=gcc HOST_CXX=g++ AR=llvm-ar RANLIB=llvm-ranlib WINDRES=llvm-windres
  # The directory has shlwapi.lib without imports: the functions are in
  # nt31_winapi.lib.
  "LDFLAGS=-L${NT31_SDK}/lib/nt31/${NT31_TRIPLE}/winapi" LIBS=-lnt31_winapi
  # --with-system-ffi finds libffi with pkg-config: only the port of
  # libffi, not the one of the build host.
  "PKG_CONFIG_LIBDIR=${NT31_PREFIX_libffi}/lib/pkgconfig")
set(palemoon_ccache)
if(NT31_COMPILER_LAUNCHER)
  set(palemoon_ccache --with-ccache=${NT31_COMPILER_LAUNCHER})
endif()

# The build system writes into its source directory (generated configure
# scripts): a copy.
nt31_copy_source_command(palemoon_copy ${palemoon_source})
set(palemoon_stage ${NT31_DIST}/palemoon)
ExternalProject_Add(palemoon
  DEPENDS libffi zlib bzip2
  SOURCE_DIR ${CMAKE_BINARY_DIR}/src/palemoon
  DOWNLOAD_COMMAND ${palemoon_copy}
  # The makefiles stop if these generated scripts are older than their sources.
  COMMAND ${CMAKE_COMMAND} -E touch <SOURCE_DIR>/platform/configure <SOURCE_DIR>/platform/js/src/configure
  # A generated old-configure in the source tree can be out of date: the
  # build makes it again.
  COMMAND ${CMAKE_COMMAND} -E remove -f <SOURCE_DIR>/platform/old-configure
    <SOURCE_DIR>/platform/js/src/old-configure
  CONFIGURE_COMMAND ${palemoon_env} OLD_CONFIGURE=<SOURCE_DIR>/platform/old-configure
    python3 <SOURCE_DIR>/configure.py --with-external-source-dir=<SOURCE_DIR>
    --enable-application=palemoon --with-branding=palemoon/branding/oldmoon --disable-devtools
    --target=${NT31_TARGET}-mingw32 --disable-ion --disable-jemalloc --disable-tests --enable-optimize
    ${palemoon_ccache}
    --disable-accessibility --disable-webrtc --disable-crashreporter --disable-updater
    --disable-maintenance-service --disable-npapi --disable-sandbox --disable-gamepad
    --disable-necko-wifi --disable-parental-controls --disable-wmf --disable-ffmpeg
    --enable-fmp4 --disable-av1
    # The ports of ports/libs/ in place of the copies in the source tree.
    --with-system-ffi
    --with-system-zlib=${NT31_PREFIX_zlib}
    --with-system-bz2=${NT31_PREFIX_bzip2}
  BUILD_COMMAND ${palemoon_env} make -j${NT31_JOBS} MAKENSISU=
  # The files as they are installed (dist/palemoon): the resources in one
  # file. The list of the application names the removal program, which the
  # installer makes: an empty file is in its place. No strip: the tool of
  # the host does not know these programs.
  INSTALL_COMMAND ${CMAKE_COMMAND} -E make_directory <BINARY_DIR>/dist/bin/uninstall
  COMMAND ${CMAKE_COMMAND} -E touch <BINARY_DIR>/dist/bin/uninstall/helper.exe
  COMMAND ${palemoon_env} make -C palemoon/installer stage-package MAKENSISU= PKG_SKIP_STRIP=1
  COMMAND ${CMAKE_COMMAND} -E rm -rf ${palemoon_stage}
  COMMAND ${CMAKE_COMMAND} -E copy_directory <BINARY_DIR>/dist/palemoon ${palemoon_stage}
  USES_TERMINAL_BUILD ON)

# The installer; see installer/oldmoon.nsi.
file(STRINGS ${palemoon_source}/palemoon/config/version.txt palemoon_version LIMIT_COUNT 1)
if(NT31_TARGET STREQUAL "mipsel")
  set(palemoon_nsis_target mips-unicode)
  set(palemoon_arch_name MIPS)
elseif(NT31_TARGET STREQUAL "powerpcle")
  set(palemoon_nsis_target ppc-unicode)
  set(palemoon_arch_name PPC)
elseif(NT31_TARGET STREQUAL "alpha")
  set(palemoon_nsis_target alpha-unicode)
  set(palemoon_arch_name Alpha)
else()
  set(palemoon_nsis_target x86-unicode)
  set(palemoon_arch_name x86)
endif()
ExternalProject_Add_Step(palemoon installer
  COMMAND ${CMAKE_COMMAND} -E make_directory ${NT31_DIST}/installers
  COMMAND ${CMAKE_COMMAND} -E env NSISDIR=${NT31_DIST}/nsis ${NT31_DIST}/nsis/makensis -V2
    -DTARGET=${palemoon_nsis_target} -DARCHNAME=${palemoon_arch_name} -DSTAGE=${palemoon_stage}
    -DOUTFILE=${NT31_DIST}/installers/oldmoon-${palemoon_version}-nt3-${NT31_ARCH}-setup.exe
    -DVERSION=${palemoon_version}
    -DICON=${palemoon_source}/palemoon/branding/oldmoon/firefox.ico
    ${CMAKE_CURRENT_LIST_DIR}/installer/oldmoon.nsi
  DEPENDEES install)
ExternalProject_Add_StepDependencies(palemoon installer nsis)
