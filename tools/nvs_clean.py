# Copies a backup of the save memory (NVS) without the WiFi names and passwords in it, so that the
# copy may go into git. The games' saves are not touched. The WiFi data is from UIFlow, the program
# that was on the M5 before the arcade.
#
#   python tools/nvs_clean.py backups/nvs_x.bin saves/nvs_x.bin
#
# It never prints a name or a password. It stops with an error if one is still in the copy.
import struct
import sys
import zlib

PAGE, HEAD, ENTRY, COUNT = 4096, 64, 32, 126
STR, BLOB, BLOB_DATA = 0x21, 0x41, 0x42
WRITTEN, ERASED = 2, 0


def secret(space, key):
    return space == "nvs.net80211" or (space == "uiflow" and key.startswith(("ssid", "pswd")))


def crc(data):
    return zlib.crc32(data, 0xFFFFFFFF) & 0xFFFFFFFF


def state(page, i):
    return (page[32 + i // 4] >> (i % 4 * 2)) & 3


def entries(image):
    # every entry in use: (page start, number, entries it takes, namespace number, type, key, value)
    for p in range(0, len(image), PAGE):
        page = image[p:p + PAGE]
        if page[:4] == b"\xff" * 4:
            continue  # an empty page
        i = 0
        while i < COUNT:
            if state(page, i) != WRITTEN:
                i += 1
                continue
            e = page[HEAD + i * ENTRY:HEAD + (i + 1) * ENTRY]
            if crc(e[0:4] + e[8:32]) != struct.unpack("<I", e[4:8])[0]:
                sys.exit("entry %d of the page at %d is damaged" % (i, p))
            value = e[24:32]
            if e[1] in (STR, BLOB, BLOB_DATA):
                size, _, want = struct.unpack("<HHI", value)
                start = HEAD + (i + 1) * ENTRY
                value = page[start:start + size]
                if crc(value) != want:
                    sys.exit("the value of entry %d of the page at %d is damaged" % (i, p))
            yield p, i, e[2], e[0], e[1], e[8:24].split(b"\0")[0].decode("latin1"), bytes(value)
            i += max(e[2], 1)


def read(image):
    # all saved values, by (namespace, key, type, piece)
    items = list(entries(image))
    names = {v[0]: key for _, _, _, space, _, key, v in items if space == 0}
    return items, names


def main(src, dst):
    image = bytearray(open(src, "rb").read())
    items, names = read(image)
    gone, kept = [], []
    for item in items:
        p, i, span, space, _, key, value = item
        if space != 0 and secret(names.get(space, ""), key):
            gone.append(value.rstrip(b"\0"))
            for n in range(i, i + span):
                image[p + 32 + n // 4] &= ~(3 << (n % 4 * 2)) & 0xFF  # 0 = erased
        else:
            kept.append(item)
    # an erased entry keeps its old bytes: wipe them all, older passwords may be in there
    for p in range(0, len(image), PAGE):
        if image[p:p + 4] == b"\xff" * 4:
            continue
        for i in range(COUNT):
            if state(image[p:p + PAGE], i) == ERASED:
                image[p + HEAD + i * ENTRY:p + HEAD + (i + 1) * ENTRY] = bytes(ENTRY)
    if list(entries(image)) != kept:
        sys.exit("the copy does not hold the same saves: nothing written")
    if any(len(v) >= 5 and v in image for v in gone):
        sys.exit("a WiFi value is still in the copy: nothing written")
    open(dst, "wb").write(image)
    print("%s: %d values kept, %d WiFi values taken out" % (dst, len(kept), len(gone)))


if __name__ == "__main__":
    main(*sys.argv[1:3])
