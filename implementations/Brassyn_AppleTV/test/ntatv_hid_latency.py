# SPDX-License-Identifier: GPL-3.0-only
"""Analyze only successful USB interrupt-IN reports of the shared-hub fixture.
PCAPs and captured input remain private; emit aggregate test measurements.
"""
import json,math,statistics,struct,sys
from pathlib import Path
def reports(path):
    with Path(path).open('rb') as f:
        header=f.read(24)
        assert len(header)==24 and header[:4]==b'\xd4\xc3\xb2\xa1' and struct.unpack_from('<I',header,20)[0]==220
        while h:=f.read(16):
            assert len(h)==16
            sec,usec,n,total=struct.unpack('<IIII',h)
            p=f.read(n);assert len(p)==n and n>=64
            status,requested,captured=struct.unpack_from('<iII',p,28)
            if p[8]==ord('C') and p[9]==1 and p[10]&128 and status==0 and n>64:
                # QEMU's usbmon writer includes the 64-byte header in len_cap.
                assert captured==n and requested==n-64
                yield sec*1_000_000_000+usec*1000,p[64:]
def usage(ch):
    if 'a'<=ch<='z':return 4+ord(ch)-ord('a')
    if '1'<=ch<='9':return 30+ord(ch)-ord('1')
    if ch=='0':return 39
    raise ValueError(ch)
def stats(xs):
    if not xs:return None
    ys=sorted(xs)
    return {'count':len(ys),'median_ms':round(statistics.median(ys),3),'p95_ms':round(ys[math.ceil(.95*len(ys))-1],3),'max_ms':round(max(ys),3)}
def analyze(d):
    d=Path(d); dataset=json.loads((d/'input-events.json').read_text()); events=dataset['events']
    start=events[0]['send_ns']; end=events[-1]['release_ns']+1_000_000_000
    keyboard=[(t,b) for t,b in reports(d/'kbd.pcap') if start<=t<=end]
    mouse=[(t,b) for t,b in reports(d/'mouse.pcap') if start<=t<=end]
    presses=[];prev=set()
    for t,b in keyboard:
        if len(b)!=8:continue
        keys=set(b[2:])- {0}
        for k in sorted(keys-prev):
            if k!=40:presses.append((t,k))
        prev=keys
    expected=[usage(e['char']) for e in events]
    observed=[k for t,k in presses]
    exact=expected==observed
    lat=[(t-e['send_ns'])/1e6 for (t,k),e in zip(presses,events)] if exact else []
    m=[(t,struct.unpack('bb',b[1:3])) for t,b in mouse if len(b)>=3 and b[1:3]!=b'\0\0']
    # Match each injected mouse event to a completed movement before the next key event.
    # Coalescing is reported rather than classified as packet loss.
    ml=[];i=0;mouse_exact=True;expected_dx=0;expected_dy=0;line_counts={}
    for j,e in enumerate(events):
        t=e['send_ns'];limit=events[j+1]['send_ns'] if j+1<len(events) else end
        line=e.get('line',0)
        index=line_counts.get(line,0);line_counts[line]=index+1
        dx=2 if index%2==0 else -1;dy=1 if index%3==0 else 0
        expected_dx+=dx;expected_dy+=dy
        # A zero-sum extra movement or a reordered pair must not pass.
        first=i
        while i<len(m) and m[i][0]<limit:i+=1
        matches=m[first:i]
        if len(matches)!=1 or matches[0][0]<t or matches[0][1]!=(dx,dy):
            mouse_exact=False
        else:
            ml.append((matches[0][0]-t)/1e6)
    mouse_exact=mouse_exact and i==len(m)
    out={'expected_key_presses':len(expected),'observed_key_presses':len(observed),'exact_hid_sequence':exact,
         'key_interrupt_latency':stats(lat),'mouse_interrupt_latency':stats(ml),
         'mouse_movement_reports':len(m),'exact_mouse_sequence':mouse_exact,'keyboard_released':not prev,'expected_relative_xy':[expected_dx,expected_dy],
         'observed_relative_xy':[sum(x for _,(x,y) in m),sum(y for _,(x,y) in m)],
         'measurement_scope':'host injection to successful emulated interrupt-IN completion; not physical HID or desktop rendering latency'}
    # Explicit fixture-only budget, not an assertion about physical hardware latency.
    out['limits_ms'] = {'p95': 50, 'max': 100}
    timing_ok = all(xs and min(xs)>=0 and sorted(xs)[math.ceil(.95*len(xs))-1]<=50 and max(xs)<=100 for xs in (lat,ml))
    out['passed'] = bool(exact and not prev and mouse_exact and lat and min(lat)>=0 and len(ml)==len(events) and out['expected_relative_xy']==out['observed_relative_xy'] and timing_ok)
    return out
def main():
    d=Path(sys.argv[1]); out=analyze(d)
    print(json.dumps(out,indent=2))
    (d/'latency-summary.json').write_text(json.dumps(out,indent=2))
    return 0 if out['passed'] else 1
if __name__=='__main__':sys.exit(main())
