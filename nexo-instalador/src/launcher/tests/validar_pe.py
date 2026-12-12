"""Verifica o arquivo PE32+ com Python 3, pefile e os fontes do pacote."""
from pathlib import Path
import hashlib
import sys
import pefile
import xml.etree.ElementTree as xml

root = Path(__file__).resolve().parents[1]
exe = Path(sys.argv[1])
pe = pefile.PE(str(exe))
assert pe.FILE_HEADER.Machine == 0x8664 and pe.OPTIONAL_HEADER.Magic == 0x20B
assert pe.OPTIONAL_HEADER.Subsystem == 2
assert pe.OPTIONAL_HEADER.DllCharacteristics & 0x160 == 0x160
assert not any(s.Characteristics & 0xa0000000 == 0xa0000000 for s in pe.sections)
assert pe.OPTIONAL_HEADER.AddressOfEntryPoint != 0
assert pe.DIRECTORY_ENTRY_BASERELOC
resources = {}
for typ in pe.DIRECTORY_ENTRY_RESOURCE.entries:
    for item in typ.directory.entries:
        lang, = item.directory.entries
        dat = lang.data.struct
        resources[(typ.id,item.id)] = pe.get_data(dat.OffsetToData, dat.Size)
for key, f in {
    (10,110): 'assets/tunel.png', (10,120): 'engine/Preparar-NEXO.ps1',
    (10,121): 'engine/controle.c', (10,122): 'engine/ffi_test.rs.txt', (10,123): 'engine/painel.rs', (24,1): 'assets/app.manifest'
}.items():
    assert resources[key] == (root/f).read_bytes(), f
assert xml.fromstring(resources[24,1]).find('.//{*}requestedExecutionLevel').get('level') == 'asInvoker'
assert (14,100) in resources and (16,1) in resources and sum(typ==3 for typ,_ in resources) == 5
for obj in pe.DIRECTORY_ENTRY_IMPORT:
    dll = obj.dll.decode().lower()
    assert dll.startswith('api-ms-win-crt-') or dll in (
        'dxgi.dll','user32.dll','gdi32.dll','gdiplus.dll','kernel32.dll','shlwapi.dll','ole32.dll',
        'shell32.dll','bcrypt.dll','comdlg32.dll','dwmapi.dll'), dll
print('PE x64 GUI OK, ícones, recursos, manifesto, importações, ASLR e NX')
print(hashlib.sha256(exe.read_bytes()).hexdigest())
