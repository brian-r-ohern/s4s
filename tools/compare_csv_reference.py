#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Compare decoded Dwell/Target Report values with independent CSV reference data."""
from __future__ import annotations
import argparse, json, math, os, sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'python/src'))
from stanag4607.reader import read_packets
from stanag4607.dwell import parse_dwell_segment

def lon180(v: float)->float: return ((v+180.0)%360.0)-180.0

def close(a,b,tol): return a is not None and b is not None and math.isclose(float(a),float(b),rel_tol=0.0,abs_tol=tol)

def main(argv=None):
 p=argparse.ArgumentParser(description='Compare STANAG 4607 Dwell/Target decoding with CSV-derived reference JSON')
 p.add_argument('binary',type=Path); p.add_argument('--reference',type=Path); p.add_argument('--max-errors',type=int,default=50)
 a=p.parse_args(argv); binary=a.binary
 ref=a.reference or ROOT/'test-data/json'/f'{binary.name}.reference.json'
 doc=json.loads(ref.read_text(encoding='utf-8'))
 decoded=[]
 for packet in read_packets(binary):
  for seg in packet.segments:
   if seg.header.segment_type_value==2: decoded.append((packet.header.mission_id,packet.header.job_id,parse_dwell_segment(seg.payload)))
 errors=[]; checked=0
 if len(decoded)!=len(doc['dwells']): errors.append(f'dwell count {len(decoded)} != reference {len(doc["dwells"])}')
 def chk(label,x,y,tol=0.0,transform=None):
  nonlocal checked
  if y is None: return
  checked+=1
  if transform and x is not None: x=transform(x)
  ok=(x==y) if tol==0 else close(x,y,tol)
  if not ok: errors.append(f'{label}: decoded={x!r} reference={y!r}')
 for i,((mission,job,d),r) in enumerate(zip(decoded,doc['dwells'])):
  base=f'dwell[{i}]'
  chk(base+'.missionId',mission,r.get('missionId')); chk(base+'.jobId',job,r.get('jobId'))
  chk(base+'.rvstNum',d.revisit_index,r.get('rvstNum')); chk(base+'.dwellNum',d.dwell_index,r.get('dwellNum'))
  chk(base+'.lastDwl',int(d.last_dwell_of_revisit) if d.last_dwell_of_revisit is not None else None,int(r['lastDwl']) if r.get('lastDwl') is not None else None)
  chk(base+'.nTotalMti',d.target_report_count,r.get('nTotalMti'))
  for name,attr,key,tol,xf in [
   ('senPosLat','sensor_latitude_deg','senPosLat',2e-6,None),('senPosLon','sensor_longitude_deg','senPosLon',2e-6,lon180),
   ('senPosElv','sensor_altitude_m','senPosElv',0.011,None),
   ('senSpeed','sensor_speed_mps','senSpeed',0.002,None),('dwellLat','dwell_area_center_latitude_deg','dwellLat',2e-6,None),
   ('dwellLon','dwell_area_center_longitude_deg','dwellLon',2e-6,lon180),('dwellHalfRng','dwell_area_range_half_extent_km','dwellHalfRng',0.009,None),
   ('dwellHalfXrng','dwell_area_angle_half_extent_deg','dwellHalfXrng',0.002,None)]: chk(base+'.'+name,getattr(d,attr),r.get(key),tol,xf)
  rr=r.get('targetReports',[])
  if len(d.target_reports)!=len(rr): errors.append(f'{base}.targets: {len(d.target_reports)} != {len(rr)}')
  for j,(t,tr) in enumerate(zip(d.target_reports,rr)):
   tb=f'{base}.target[{j}]'
   for name,attr,key,tol,xf in [
    ('tgtLat','latitude_deg','tgtLat',6e-5,None),('tgtLon','longitude_deg','tgtLon',6e-5,lon180),
    ('tgtElv','geodetic_height_m','tgtElv',0.01,None),('rdot','line_of_sight_velocity_mps','rdot',0.006,None),
    ('snr_dB','snr_db','snr_dB',0.01,None),
    ('rngErr','slant_range_uncertainty_m','rngErr',0.011,None),('xRngErr','cross_range_uncertainty_m','xRngErr',0.051,None),
    ('disApp','truth_tag_application','disApp',0,None),('disEnt','truth_tag_entity','disEnt',0,None)]:
    if getattr(t,attr) is not None: chk(tb+'.'+name,getattr(t,attr),tr.get(key),tol,xf)
   if t.radar_cross_section_dbsm is not None: chk(tb+'.rcs_dB',t.radar_cross_section_dbsm,tr.get('rcs_dB'),0.01)
 if errors:
  print(f'CSV semantic comparison FAILED: {len(errors)} difference(s), {checked} values checked',file=sys.stderr)
  for e in errors[:a.max_errors]: print('  '+e,file=sys.stderr)
  return 1
 print(f'CSV semantic comparison PASS: {binary.name}: {len(decoded)} dwells, {sum(len(d.target_reports) for _,_,d in decoded)} targets, {checked} values checked')
 return 0
if __name__=='__main__': raise SystemExit(main())
#!/usr/bin/env python3
