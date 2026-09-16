FROM debian:13

RUN apt-get update; apt-get install --no-install-recommends -y clang llvm lld python3
COPY ["./convert_libs.sh", "./ar_split.py", "/usr/local/bin/"]
COPY ["./mstools/", "/usr/src/mstools"]
RUN chmod -R 755 /usr/src/mstools; /usr/local/bin/convert_libs.sh

COPY ["./foo.c", "/usr/src/"]
RUN clang -target i386-pc-windows-msvc -fuse-ld=lld -c /usr/src/foo.c \
        -I /usr/src/mstools/h -o /tmp/foo.obj \
    && clang -target i386-pc-windows-msvc -fuse-ld=lld /tmp/foo.obj -o /tmp/foo.exe \
        -L /usr/src/mstools/newlib/i386 -luser32 -lkernel32 -nostdlib \
        -Wl,-entry:WinMainCRTStartup -Wl,-subsystem:windows -Wl,/safeseh:no \
    && rm -f /tmp/foo.obj /tmp/foo.exe
