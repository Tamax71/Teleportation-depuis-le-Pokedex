import ctypes as c,struct,tomllib,zipfile,sys
d=open('bin/windows-x64/mod.dll','rb').read()
def get(p,t='I'):return struct.unpack_from('<'+t,d,p)[0]
pe=get(60);q=pe+24;b=get(q+24,'Q');s=get(q+56)
mm=c.CDLL(None).mmap;mm.restype=c.c_void_p
assert mm(c.c_void_p(b),s,7,0x22,-1,0)==b
for i in range(get(pe+6,'H')):
 r,k,a=struct.unpack_from('<III',d,q+get(pe+20,'H')+40*i+12)
 if k:c.memmove(b+r,d[a:a+k],k)
def val(p,t=c.c_uint32):return t.from_address(b+p).value
e=get(q+112)
exp={c.string_at(b+val(val(e+32)+4*i)):val(val(e+28)+4*val(val(e+36)+2*i,c.c_uint16)) for i in range(val(e+24))}
assert set(exp)=={b'mod_init',b'modtopia_api_version'}
assert val(exp[b'modtopia_api_version'])==12
assert get(q+120)==0 or val(get(q+120))==0,'unexpected imports'
lib=c.CDLL('./mock.so')
scenario=int(sys.argv[1]) if len(sys.argv)>1 else 0
result=lib.run(c.c_void_p(b+exp[b'mod_init']),scenario)
logs=[a.value.decode() for a in ((c.c_char*100)*200).in_dll(lib,'logs') if a.value]
print(scenario, result, *logs,sep=" | ")
assert result==0
