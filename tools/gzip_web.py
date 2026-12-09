#!/usr/bin/env python3
"""Generate gzip assets from source headers; keep plain HTML as compatibility fallback."""
import gzip, pathlib, re, sys
root = pathlib.Path(sys.argv[1])
out = ['#pragma once', '// Generated, do not edit.']
for file, variable, target in [('web_page.h','WEB','GZIP_MAIN'),('setup_page.h','SETUP_WEB','GZIP_SETUP'),('setup_page.h','UPDATE_WEB','GZIP_UPDATE')]:
    source = (root/file).read_text(encoding='utf-8')
    match = re.search(r'const char '+variable+r'\[\] PROGMEM = R"([A-Z]+)\((.*?)\)\1";', source, re.S)
    assert match, variable
    data = match.group(2).encode('utf-8')
    compressed = gzip.compress(data, compresslevel=9, mtime=0)
    assert gzip.decompress(compressed) == data
    print(variable, len(data), '->', len(compressed), 'bytes')
    out.append('static const uint8_t '+target+'[] PROGMEM = {')
    for pos in range(0,len(compressed),24):
        out.append(','.join(str(b) for b in compressed[pos:pos+24])+',')
    out.append('};')
(root/'web_gzip.h').write_text('\n'.join(out)+'\n', encoding='utf-8')
