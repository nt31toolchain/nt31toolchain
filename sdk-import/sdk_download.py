#!/usr/bin/env python3
"""Takes the files that nt31-sdk-import reads from a CD-ROM image (ISO 9660):
from a local .iso file, or from a known image on archive.org.

Usage: sdk_download.py <id or .iso file> <output directory>

The files to take are those of the list of known files of the product
(*.sha256, see nt31_sdk_import.py); each one is compared with its check
sum. From archive.org only these files are transferred (HTTP range
requests), not the whole image; an image that archive.org has only in a
compressed archive is transferred whole and extracted. The result is a
directory that nt31-sdk-import reads as a source.

The CD-ROMs are the property of Microsoft. This program only reads images
that the user gives or names; a licence for their use is the matter of the
user.
"""
import concurrent.futures
import hashlib
import os
import shutil
import struct
import sys
import urllib.request
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
SECTOR = 2048

# The known images: the list of known files, the directory on the CD-ROM
# that the list is relative to, the image on archive.org and its size and
# SHA-256. "archive": the image is in a ZIP archive on archive.org (url),
# with that size and SHA-256 of the archive and the name of the image in it.
IMAGES = {
    "nt31sdk": {
        "name": 'Windows NT 3.1 SDK ("Win32 SDK, Final Release", 1993)',
        "manifest": "mstools.sha256",
        "root": "MSTOOLS",
        "url": "https://archive.org/download/win32-sdk-final-release-nt-31/"
               "Microsoft%20Win32%20Software%20Development%20Kit%20Final%20Release%20Version%203.1.iso",
        "size": 362647552,
        "sha256": "95699342429b355ed407a3f626bdbb854c3a0d25d5781ba55612dcb1ffc64ae7",
    },
    "nt31alpha": {
        "name": "Windows NT 3.1 for Alpha AXP with the Win32 SDK for Alpha (DEC master, September 1993)",
        "manifest": "mstools-alpha.sha256",
        "root": "MSTOOLS",
        "url": "https://archive.org/download/windows-nt-3.1-alpha-axp-final-master-sept.-1993-digital-dec/"
               "Windows%20NT%203.1%20Alpha%20AXP%20-%20Final%20Master%20-%20Sept.%201993%20-%20Digital%20(DEC).zip",
        "size": 246587392,
        "sha256": "76cc14a861aa3fc5a18ce6cd5867721692bb7e25374797efe045e10130515f36",
        "archive": {
            "size": 109114417,
            "sha256": "152e0633ab4bde00c05be77ef1eca0b7054d7fde0b9bbcd8dc783cbf216d3f4b",
            "member": "Windows NT 3.1 Alpha AXP - Final Master - Sept. 1993 - Digital (DEC).iso",
        },
    },
    "nt351sdk": {
        "name": "Win32 SDK for Windows NT 3.51 (June 1995)",
        "manifest": "nt351sdk.sha256",
        "root": "MSTOOLS",
        "url": "https://archive.org/download/ntsdk351/NTSDK351.iso",
        "size": 441427968,
        "sha256": "84a2d7d845de19405b14ed86505b1d379a63453e79ac3a7089ceb32110237e15",
    },
}
# The images that --download takes without a list: all that the toolchain
# uses for its targets.
RECOMMENDED = ("nt31sdk", "nt31alpha", "nt351sdk")


class LocalImage:
    def __init__(self, path):
        self.path = path
        self.label = path

    def read(self, offset, size):
        with open(self.path, "rb") as f:
            f.seek(offset)
            return f.read(size)


class RemoteImage:
    """An image on a web server that answers range requests."""

    def __init__(self, url, size):
        self.url = url
        self.size = size
        self.label = url
        # archive.org redirects to the server that has the file; the
        # requests after the first one go there directly.
        request = urllib.request.Request(url, headers={"Range": "bytes=0-0"})
        with urllib.request.urlopen(request, timeout=60) as response:
            if response.status != 206:
                raise OSError("%s: the server does not answer range requests" % url)
            self.url = response.geturl()

    def read(self, offset, size):
        if size == 0:
            return b""
        request = urllib.request.Request(
            self.url, headers={"Range": "bytes=%d-%d" % (offset, offset + size - 1)})
        for attempt in range(4):
            try:
                with urllib.request.urlopen(request, timeout=120) as response:
                    data = response.read()
                if len(data) == size:
                    return data
            except OSError:
                if attempt == 3:
                    raise
        raise OSError("%s: short read at %d" % (self.url, offset))


def _entries(image, extent, length):
    """The records of an ISO 9660 directory: name -> (extent, length,
    directory)."""
    data = image.read(extent * SECTOR, length)
    entries = {}
    position = 0
    while position < len(data):
        size = data[position]
        if size == 0:
            # Records do not cross a sector boundary.
            position = (position // SECTOR + 1) * SECTOR
            continue
        record = data[position:position + size]
        start, = struct.unpack_from("<I", record, 2)
        data_length, = struct.unpack_from("<I", record, 10)
        flags = record[25]
        name = record[33:33 + record[32]]
        position += size
        if name in (b"\x00", b"\x01"):
            continue
        name = name.decode("ascii", "replace").split(";")[0].rstrip(".").lower()
        entries[name] = (start, data_length, bool(flags & 2))
    return entries


class Iso:
    def __init__(self, image):
        self.image = image
        descriptor = image.read(16 * SECTOR, SECTOR)
        if descriptor[1:6] != b"CD001":
            raise ValueError("%s is not an ISO 9660 image" % image.label)
        block, = struct.unpack_from("<H", descriptor, 128)
        if block != SECTOR:
            raise ValueError("%s: block size %d is not supported" % (image.label, block))
        root = descriptor[156:190]
        self.root = (struct.unpack_from("<I", root, 2)[0], struct.unpack_from("<I", root, 10)[0], True)
        self.directories = {}

    def lookup(self, path):
        """(extent, length, directory) of a path in any letter case, or
        None."""
        node = self.root
        for part in [p for p in path.lower().split("/") if p]:
            if not node[2]:
                return None
            if node[0] not in self.directories:
                self.directories[node[0]] = _entries(self.image, node[0], node[1])
            node = self.directories[node[0]].get(part)
            if node is None:
                return None
        return node


def manifest_files(manifest):
    with open(os.path.join(HERE, manifest)) as f:
        return [line.rstrip("\n").split("  ", 1) for line in f
                if line.strip() and not line.startswith("#")]


def find_root(iso, root):
    """The directory of the files: root on the CD-ROM, or the image root."""
    node = iso.lookup(root)
    return root if node and node[2] else ""


def extract(image, manifest, root, output, say, workers=8):
    """Writes the files of the manifest from the image to output; returns
    the number of files that are missing or different."""
    iso = Iso(image)
    base = find_root(iso, root)
    files = manifest_files(manifest)
    # The directories first (one request each), then the files in
    # parallel.
    located = [(expected, name, iso.lookup(base + "/" + name)) for expected, name in files]
    problems = 0

    def take(item):
        expected, name, node = item
        if node is None or node[2]:
            return "missing: %s" % name
        data = image.read(node[0] * SECTOR, node[1])
        if hashlib.sha256(data).hexdigest() != expected:
            return "different: %s" % name
        target = os.path.join(output, *name.split("/"))
        os.makedirs(os.path.dirname(target), exist_ok=True)
        with open(target, "wb") as f:
            f.write(data)
        return None

    with concurrent.futures.ThreadPoolExecutor(max_workers=workers) as pool:
        for done, result in enumerate(pool.map(take, located), 1):
            if result:
                say("  " + result)
                problems += 1
            if done % 50 == 0:
                say("  %d of %d files" % (done, len(located)))
    return problems


def file_sha256(path):
    digest = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def identify(path):
    """The id of a known image and whether the file is its archive, from
    the size and the SHA-256 of a local file; (None, False) if it is not
    known."""
    size = os.path.getsize(path)
    candidates = [(key, False) for key, image in IMAGES.items() if image["size"] == size]
    candidates += [(key, True) for key, image in IMAGES.items()
                   if image.get("archive", {}).get("size") == size]
    if not candidates:
        return None, False
    digest = file_sha256(path)
    for key, is_archive in candidates:
        info = IMAGES[key]["archive"] if is_archive else IMAGES[key]
        if info["sha256"] == digest:
            return key, is_archive
    return None, False


def download(url, path, say):
    """Transfers a whole file."""
    with urllib.request.urlopen(url, timeout=120) as response, open(path, "wb") as f:
        done = 0
        for block in iter(lambda: response.read(1 << 20), b""):
            f.write(block)
            done += len(block)
            if done % (16 << 20) < len(block):
                say("  %d MB" % (done >> 20))


def image_from_archive(key, archive, work, say):
    """Extracts the image of a known archive into work and checks it;
    returns its path."""
    info = IMAGES[key]
    member = info["archive"]["member"]
    path = os.path.join(work, key + ".iso")
    say("%s: extracting %s" % (info["name"], member))
    with zipfile.ZipFile(archive) as z, z.open(member) as src, open(path, "wb") as dst:
        shutil.copyfileobj(src, dst, 1 << 20)
    if os.path.getsize(path) != info["size"] or file_sha256(path) != info["sha256"]:
        raise ValueError("%s: the image in %s is not the known one" % (info["name"], archive))
    return path


def take_image(source, cache, say):
    """source: an id of IMAGES (from archive.org) or a local .iso file.
    Returns the directory with the extracted files."""
    if source in IMAGES:
        key, is_archive = source, False
        image = None
    else:
        key, is_archive = identify(source)
        if key is None:
            raise ValueError("%s is not a known CD-ROM image (%s)" % (
                source, ", ".join(info["name"] for info in IMAGES.values())))
    info = IMAGES[key]
    output = os.path.join(cache, key)
    stamp = os.path.join(output, ".complete")
    if os.path.exists(stamp):
        say("%s: already in %s" % (info["name"], output))
        return output
    work = os.path.join(cache, key + ".work")
    os.makedirs(work, exist_ok=True)
    try:
        if source in IMAGES and "archive" in info:
            archive = os.path.join(work, key + ".zip")
            say("%s: transferring the archive from %s" % (info["name"], info["url"]))
            download(info["url"], archive, say)
            if file_sha256(archive) != info["archive"]["sha256"]:
                raise ValueError("%s: the archive is not the known one" % info["url"])
            source, is_archive = archive, True
        if source in IMAGES:
            say("%s: reading the necessary files from %s" % (info["name"], info["url"]))
            image = RemoteImage(info["url"], info["size"])
        else:
            if is_archive:
                source = image_from_archive(key, source, work, say)
            say("%s: reading the necessary files from %s" % (info["name"], source))
            image = LocalImage(source)
        problems = extract(image, info["manifest"], info["root"], output, say)
        if problems:
            raise ValueError("%s: %d files are missing or different" % (image.label, problems))
    finally:
        shutil.rmtree(work, ignore_errors=True)
    open(stamp, "w").close()
    return output


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    print(take_image(sys.argv[1], sys.argv[2], print))
