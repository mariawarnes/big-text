import pathlib, struct
b = pathlib.Path('dist/crash-dumps/SkyrimSE.exe_261002_084146.dmp').read_bytes()
def u(fmt, off): return struct.unpack_from('<' + fmt, b, off)
n, directory = u('II', 8)
streams = {u('III', directory+12*i)[0]: u('III', directory+12*i)[1:] for i in range(n)}
mods=[]
r=streams[4][1]
for i in range(u('I',r)[0]):
    p=r+4+i*108
    base,size,_,_,name=u('QIIII',p)
    length=u('I',name)[0]
    path=b[name+4:name+4+length].decode('utf-16le')
    mods.append((base,size,path))
def symbol(addr):
    for base,size,path in mods:
        if base<=addr<base+size: return pathlib.PureWindowsPath(path).name+'+'+hex(addr-base)
    return hex(addr)
r=streams[3][1]
for i in range(u('I',r)[0]):
    p=r+4+i*48
    tid=u('I',p)[0]; stack,sz,sr,cs,cr=u('QIIII',p+24)
    print('Thread',tid,'RIP',symbol(u('Q',cr+248)[0]),'RSP',hex(u('Q',cr+152)[0]))
    for off in range(0,min(sz,16384),8):
        addr=u('Q',sr+off)[0]; s=symbol(addr)
        if '+' in s: print(hex(stack+off),s)
print('Modules:')
for base,size,path in mods: print(hex(base),path)
