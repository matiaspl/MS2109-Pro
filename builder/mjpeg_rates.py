"""Patch the pinned MS2109-Pro release's 1080p MJPEG timing writer.

The five slots advertise 30, 29.97, 25, 24 and 23.976 fps. The descriptor
length stays fixed. Actual capture cadence requires hardware qualification.
"""
import hashlib

RELEASE_SHA256 = '7a8379955877f550f2a9048e86afd3bd6bb0d5b7c265197ffc55401e9442c33a'
INTERVALS = (333333, 333667, 400000, 416667, 417083)


def build_production_rates(release):
    if hashlib.sha256(release).hexdigest() != RELEASE_SHA256:
        raise ValueError('Expected the pinned October 12 release image')
    n = int.from_bytes(release[2:4], 'big')
    if len(release) != 2048 or n + 52 > len(release):
        raise ValueError('Unexpected EEPROM layout')
    # The release writes the default at D885 and the first interval at D88A.
    writer = bytes.fromhex('90 d8 8a 74 15 f0 a3 74 16 f0 a3 74 05 f0 a3 74 00 f0')
    if release.count(writer) != 1:
        raise ValueError('Expected unique 1080p interval writer')
    pos = release.index(writer)
    if not 48 <= pos <= 48 + n - len(writer):
        raise ValueError('Interval writer outside overlay')
    helper_addr = 0xcc00 + n
    return_addr = 0xcc00 + pos + len(writer) - 48
    helper = bytearray()
    # The untouched fourth byte of each interval is zero in the stock table.
    for address, interval in ((0xd88e, INTERVALS[1]),
                              (0xd896, INTERVALS[3]),
                              (0xd89a, INTERVALS[4])):
        helper.extend((0x90, address >> 8, address & 255))
        for i, value in enumerate(interval.to_bytes(4, 'little')[:3]):
            if i:
                helper.append(0xa3)
            helper.extend((0x74, value, 0xf0))
    # Restore the accumulator and DPTR as left by the original writer.
    helper.extend(bytes.fromhex('90 d8 8d 74 00 02'))
    helper.extend(return_addr.to_bytes(2, 'big'))
    new_n = n + len(helper)
    if new_n + 52 > len(release) or any(v != 0xff for v in release[52+n:52+new_n]):
        raise ValueError('Insufficient EEPROM space for timing helper')
    image = bytearray(release)
    # Replace the final zero store with a jump to the helper. The high byte
    # already contains zero and DPTR has advanced to D88D.
    image[pos+len(writer)-3:pos+len(writer)] = b'\x02' + helper_addr.to_bytes(2, 'big')
    image[48+n:48+new_n] = helper
    image[2:4] = new_n.to_bytes(2, 'big')
    image[48+new_n:50+new_n] = (sum(image[2:48]) & 65535).to_bytes(2, 'big')
    image[50+new_n:52+new_n] = (sum(image[48:48+new_n]) & 65535).to_bytes(2, 'big')
    return bytes(image)
