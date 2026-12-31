import struct
from pathlib import Path

def files(path):
    with open(path,'rb') as f:
        size, magic, count, stride, offset = struct.unpack('<I4sIII',f.read(20))
        if (size,magic,stride)!=(20,b'PFF3',36) or offset+count*stride>Path(path).stat().st_size:
            raise ValueError(path)
        f.seek(offset)
        for flags,start,length,stamp,name,crc in struct.iter_unpack('<IIII16sI',f.read(count*stride)):
            if flags: continue
            if start+length>offset: raise ValueError(name)
            key=name.split(b'\0')[0].decode('latin1').lower()
            yield key,start,length
