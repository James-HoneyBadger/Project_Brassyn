import hivex,struct,sys
from pathlib import Path
a,o=map(Path,sys.argv[1:]); assert not o.exists()
h=hivex.Hivex(str(a),write=True)
sel=h.node_get_child(h.root(),'Select'); cur=h.value_dword(h.node_get_value(sel,'Current')); default=h.value_dword(h.node_get_value(sel,'Default'));assert cur==default==1
cs=h.node_get_child(h.root(),'ControlSet001');services=h.node_get_child(cs,'Services');assert not h.node_get_child(services,'hbusb')
n=h.node_add_child(services,'hbusb')
for k,v,t in [('Type',1,4),('Start',0,4),('ErrorControl',0,4),('Group','Base',1),('ImagePath','system32\\DRIVERS\\hbusb.sys',2),('DisplayName','HB USB Companion Route (diagnostic)',1)]:
 h.node_set_value(n,dict(key=k,t=t,value=struct.pack('<I',v) if t==4 else (v+'\0').encode('utf-16le')))
h.commit(str(o))
r=hivex.Hivex(str(o));root=r.node_get_child(r.root(),'ControlSet001');node=r.node_get_child(r.node_get_child(root,'Services'),'hbusb');assert r.value_dword(r.node_get_value(node,'Start'))==0
print('Created verified HBusb boot-start service only on disposable image')
