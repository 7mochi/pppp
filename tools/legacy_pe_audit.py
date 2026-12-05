"""Inspect Windows binaries on a modern host; optionally check imports against an old OS."""
import argparse
import struct
from pathlib import Path


class PE:
    def __init__(self, path):
        self.path = path
        self.data = path.read_bytes()
        if self.data[:2] != b'MZ':
            raise ValueError('not an MZ executable')
        header = self.unpack('I', 0x3c)[0]
        if self.data[header:header + 4] != b'PE\0\0':
            raise ValueError('not a PE executable')
        self.machine, count, _, _, _, size, self.flags = self.unpack('HHIIIHH', header + 4)
        opt = header + 24
        magic = self.unpack('H', opt)[0]
        if magic not in (0x10b, 0x20b):
            raise ValueError('unsupported optional header')
        self.width = 4 if magic == 0x10b else 8
        self.os = self.unpack('HH', opt + 40)
        self.subsystem_version = self.unpack('HH', opt + 48)
        self.subsystem = self.unpack('H', opt + 68)[0]
        self.headers = self.unpack('I', opt + 60)[0]
        directory = 96 if self.width == 4 else 112
        n = min(16, self.unpack('I', opt + directory - 4)[0])
        if directory + n * 8 > size:
            raise ValueError('truncated data directories')
        self.directories = [self.unpack('II', opt + directory + i * 8) for i in range(n)]
        self.directories += [(0, 0)] * (16 - n)
        self.sections = [self.unpack('IIII', opt + size + i * 40 + 8) for i in range(count)]

    def unpack(self, fmt, offset):
        return struct.unpack_from('<' + fmt, self.data, offset)

    def offset(self, rva):
        if rva < self.headers and rva < len(self.data):
            return rva
        for _, start, raw_size, raw in self.sections:
            if start <= rva < start + raw_size:
                return raw + rva - start
        raise ValueError('unmapped RVA 0x%x' % rva)

    def string(self, rva):
        start = self.offset(rva)
        return self.data[start:self.data.index(b'\0', start)].decode('ascii')

    def imports(self):
        rva, size = self.directories[1]
        if not rva:
            return
        for i in range(size // 20):
            lookup, stamp, chain, name, address = self.unpack('IIIII', self.offset(rva + i * 20))
            if not (lookup or stamp or chain or name or address):
                return
            symbols = []
            thunk = lookup or address
            ordinal = 1 << (self.width * 8 - 1)
            while True:
                value = self.unpack('I' if self.width == 4 else 'Q', self.offset(thunk))[0]
                if not value:
                    break
                symbols.append('#%d' % (value & 0xffff) if value & ordinal else self.string(value + 2))
                thunk += self.width
            yield self.string(name), symbols
        raise ValueError('unterminated import directory')

    def exports(self):
        rva, size = self.directories[0]
        if not rva:
            return set(), set()
        _, _, _, _, _, base, count, names, funcs, pointers, ordinals = self.unpack(
            'IIHHIIIIIII', self.offset(rva))
        present, forwarded = set(), set()
        addresses = [self.unpack('I', self.offset(funcs + 4 * i))[0] for i in range(count)]
        for i, addr in enumerate(addresses):
            if addr:
                key = '#%d' % (base + i)
                present.add(key)
                if rva <= addr < rva + size:
                    forwarded.add(key)
        for i in range(names):
            name = self.string(self.unpack('I', self.offset(pointers + 4 * i))[0])
            index = self.unpack('H', self.offset(ordinals + 2 * i))[0]
            if addresses[index]:
                present.add(name)
                if rva <= addresses[index] < rva + size:
                    forwarded.add(name)
        return present, forwarded

    def tls(self):
        rva, _ = self.directories[9]
        if not rva:
            return None
        start, end, _, callbacks, zero, _ = self.unpack(
            'IIIIII' if self.width == 4 else 'QQQQII', self.offset(rva))
        return end - start, zero, callbacks


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', type=Path, help='clean deployment directory containing PPPP DLLs')
    parser.add_argument('--arch', choices=('x86', 'x64'), required=True)
    parser.add_argument('--minimum', choices=('nt4', 'win98', 'win2000', 'xp', 'ws2003'), required=True)
    parser.add_argument('--system-dir', type=Path, help='DLLs copied from the actual target OS of matching bitness')
    args = parser.parse_args()
    version = {'nt4': (4, 0), 'win98': (4, 10), 'win2000': (5, 0), 'xp': (5, 1), 'ws2003': (5, 2)}[args.minimum]
    if args.arch == 'x64' and version < (5, 2):
        parser.error('x64 requires XP x64 / Server 2003 x64 (use ws2003) or newer')
    machine = 0x14c if args.arch == 'x86' else 0x8664
    binaries = {p.name.lower(): p for p in args.directory.iterdir() if p.suffix.lower() == '.dll'}
    if 'pppp_c.dll' not in binaries:
        parser.error('pppp_c.dll missing from deployment directory')
    system = {p.name.lower(): p for p in args.system_dir.iterdir() if p.suffix.lower() == '.dll'} if args.system_dir else {}
    failures = []
    reviews = []
    checked = {}
    for path in sorted(binaries.values()):
        pe = PE(path)
        print('\n%s: machine=%04x OS=%s subsystem=%s (%d)' % (path.name, pe.machine, pe.os, pe.subsystem_version, pe.subsystem))
        if pe.machine != machine or pe.width != (4 if args.arch == 'x86' else 8) or not pe.flags & 0x2000:
            failures.append('%s: wrong architecture or not a DLL' % path.name)
        if pe.os > version or pe.subsystem_version > version:
            failures.append('%s: PE version exceeds target' % path.name)
        tls = pe.tls()
        if tls:
            print('  TLS template=%d bytes, zero fill=%d, callbacks=0x%x' % tls)
            reviews.append('%s: native TLS directory present; verify dynamic loading on target' % path.name)
        if pe.directories[13][0]:
            reviews.append('%s: delay imports present (not inspected)' % path.name)
        for module, symbols in pe.imports():
            print('  %s: %s' % (module, ', '.join(symbols)))
            key = module.lower()
            if key.startswith(('api-ms-win-', 'ext-ms-win-', 'vcruntime', 'msvcp1', 'ucrtbase')):
                failures.append('%s: dependency outside legacy MSVCRT policy: %s' % (path.name, module))
            if key not in binaries and not args.system_dir:
                continue
            dep = binaries.get(key) or system.get(key)
            if not dep:
                failures.append('%s: missing dependency %s' % (path.name, module))
                continue
            if dep not in checked:
                other = PE(dep)
                if other.machine != machine:
                    failures.append('%s: dependency has wrong architecture' % dep.name)
                checked[dep] = other.exports()
            present, forwarded = checked[dep]
            for symbol in symbols:
                if symbol not in present:
                    failures.append('%s: %s lacks %s' % (path.name, module, symbol))
                elif symbol in forwarded:
                    reviews.append('%s: %s!%s is forwarded; verify on target' % (path.name, module, symbol))
    if not args.system_dir:
        reviews.append('No target OS DLLs supplied; system imports were listed, not verified.')
    for item in failures:
        print('FAIL:', item)
    for item in reviews:
        print('REVIEW:', item)
    print('\n%d failures, %d items requiring review. Static inspection does not prove runtime or CPU compatibility.' % (len(failures), len(reviews)))
    return 1 if failures else 2 if reviews else 0


if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except (OSError, ValueError, IndexError, struct.error) as exc:
        raise SystemExit('PE audit failed: %s' % exc)
