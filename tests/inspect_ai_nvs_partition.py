"""Print resolved generated partition metadata; no flash access."""
from pathlib import Path
import struct
p=Path(".pio/build/nodemcu-32s/partitions.bin")
rows=[]
for off in range(0,len(p.read_bytes()),32):
    row=p.read_bytes()[off:off+32]
    if len(row)!=32:break
    magic,t,sub,start,size,label,flags=struct.unpack("<HBBII16sI",row)
    if magic!=0x50AA:break
    name=label.split(b"\x00",1)[0].decode("ascii")
    rows.append((name,t,sub,start,size,flags))
    print(f"PARTITION {name} offset=0x{start:x} bytes={size}")
nvs=[r for r in rows if r[0]=="nvs" and r[1:3]==(1,2)]
assert len(nvs)==1,"NVS partition missing"
assert len([r for r in rows if r[1]==0 and r[2] in (16,17)])==2,"Dual OTA slots missing"
print(f"NVS partition total bytes={nvs[0][4]}; live free space NOT measured")
