"""c2tab.py: reads tables out of C2.DLL by address; from the shell: those of the scheduler."""
import struct,pathlib
b=(pathlib.Path(__file__).resolve().parent.parent.parent/'toolchain/msvc7.0/Bin/C2.DLL').read_bytes()
S=[(0x10701000,0x14a810,0x1000),(0x1084c000,0x17fea,0x14c000),(0x10864000,0x324c8,0x164000)]
def off(va):
    for s,vs,ro in S:
        if s<=va<s+vs: return ro+va-s
def rd(va,fmt): return struct.unpack_from('<'+fmt,b,off(va))
if __name__=='__main__':
    print('width per cpu (108536f8, shorts?)',rd(0x108536f8,'8h'))
    print('10853700',rd(0x10853700,'8h'))
    print('units per cpu 10853708',rd(0x10853708,'8h'))
    for cpu in range(4):
        print('cpu',cpu,'prio shifts',rd(0x10853750+cpu*0x12,'9h'),' unit pairs',rd(0x10853710+cpu*0x10,'8h'))
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
