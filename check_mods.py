#!/usr/bin/env python3
"""Check stripped .ko artifacts: vermagic + undefined symbols that the vendor
kernel is known NOT to export (framework leftovers)."""
import glob
import os
import re
import struct
import sys

BAD = re.compile(r'^(phy_|of_phy_|devm_phy_|extcon_|usb_role_|acpi_|pci_|'
                 r'phy_mipi_dphy|mipi_dphy|nvmem_|reset_control_|'
                 r'usb_phy_|otg_)')


def undefined_syms(path):
    data = open(path, 'rb').read()
    hdr = struct.unpack_from('<HHIQQQIHHHHHH', data, 16)
    e_shoff, e_shentsize, e_shnum, e_shstrndx = hdr[5], hdr[10], hdr[11], hdr[12]
    shdrs = [struct.unpack_from('<IIQQQQIIQQ', data, e_shoff + i * e_shentsize)
             for i in range(e_shnum)]
    shstr = shdrs[e_shstrndx]
    st = data[shstr[4]:shstr[4] + shstr[5]]

    def nm(n):
        return st[n:st.index(b'\x00', n)].decode()

    strtab = symtab = None
    for s in shdrs:
        name = nm(s[0])
        if name == '.strtab':
            strtab = data[s[4]:s[4] + s[5]]
        if name == '.symtab':
            symtab = s
    out = []
    if symtab and strtab:
        for off in range(symtab[4], symtab[4] + symtab[5], symtab[9]):
            sn, si, so, shndx, sv, ss = struct.unpack_from('<IBBHQQ', data, off)
            if shndx == 0 and sn:
                out.append(strtab[sn:strtab.index(b'\x00', sn)].decode())
    vm = re.search(rb'vermagic=[ -~]+', data)
    return out, (vm.group(0).decode() if vm else '?')


def main():
    d = sys.argv[1] if len(sys.argv) > 1 else '.'
    files = sorted(glob.glob(os.path.join(d, '*.ko')))
    if not files:
        print('no .ko found in', d)
        return 1
    total_bad = []
    for f in files:
        undef, vm = undefined_syms(f)
        bad = [s for s in undef if BAD.match(s)]
        total_bad += bad
        print('%-22s %7d bytes  undef=%3d  BAD=%s' %
              (os.path.basename(f), os.path.getsize(f), len(undef),
               ','.join(bad) if bad else 'none'))
        print('    ', vm)
    print()
    print('TOTAL BAD:', sorted(set(total_bad)) if total_bad else 'NONE (clean)')
    return 1 if total_bad else 0


if __name__ == '__main__':
    sys.exit(main())
