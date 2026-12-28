"""Regression coverage for explicit OLD CS3 e-motion DP audio references."""
import hashlib
import json
from pathlib import Path
import sys
import unittest

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'tools/offdisc'))
import chart_catalog as C
from megamix import content_id,validate_manifest

THIRD='songs/1st_style/third_74/song.txt'
USA='songs/beatmania_usa/usa_35/song.txt'
ADDITIONS={0xf2:'/a/70/4c',0xf6:'/a/4d/1e',0xfa:'/a/70/4c',0xfe:'/a/4d/1e'}
OLD_SHA='fae55674e8b24224b156b052a06219c97f160ad77dc762a9e57e6c30fd7be114'

def desc(recipe,path):
 r=json.loads((ROOT/'release-inputs/recipes'/recipe).read_bytes())
 step=r['files'][path]
 data=(ROOT/'release-inputs/blobs'/step['blob']).read_bytes()
 fields={}
 for line in data.splitlines():
  if line.startswith(b'F '):
   _,field,_,asset=line.decode('ascii').split()
   field=int(field,16)
   if field in fields:raise ValueError('duplicate descriptor field')
   fields[field]=asset
 return data,fields,r

def select_sound(fields,dp,diff,backing=False):
 # Native 0x1e4050/0x1e3f30: exact difficulty+side, then same
 # difficulty SP, then HYPER of the recursively selected side.
 at=0xe8+8*(2,0,1,3,0)[diff]+2*dp+(4 if backing else 0)
 if at in fields:return fields[at]
 if dp:
  value=select_sound(fields,0,diff,backing)
  if value:return value
 return select_sound(fields,dp,1,backing) if diff!=1 else None

class OldCS3DPAudio(unittest.TestCase):
 def test_only_four_missing_fields_added(self):
  data,fields,r=desc('third-append.json',THIRD)
  lines=data.splitlines(keepends=True)
  added=[f'F {f:x} 2 {v}\n'.encode()for f,v in ADDITIONS.items()]
  self.assertEqual([line for line in lines if line in added],added)
  old=b''.join(line for line in lines if line not in added)
  self.assertEqual(hashlib.sha256(old).hexdigest(),OLD_SHA)
  self.assertEqual(r['package']['files'][THIRD],dict(bytes=len(data),sha256=hashlib.sha256(data).hexdigest()))
  self.assertEqual(r['package']['content_id'],content_id(r['package']))
  validate_manifest(r['package'])
  for asset in set(ADDITIONS.values()):self.assertIn(asset.lstrip('/'),r['package']['files'])

 def test_native_audio_selection_and_unaffected_modes(self):
  _,fields,_=desc('third-append.json',THIRD)
  old={k:v for k,v in fields.items()if k not in ADDITIONS}
  for diff in (0,2):
   self.assertEqual((select_sound(old,1,diff),select_sound(old,1,diff,True)),('/a/5f/15','/a/1b/5f'))
   self.assertEqual((select_sound(fields,1,diff),select_sound(fields,1,diff,True)),('/a/70/4c','/a/4d/1e'))
  for dp,diff in ((0,0),(0,1),(0,2),(1,1)):
   for backing in (False,True):self.assertEqual(select_sound(old,dp,diff,backing),select_sound(fields,dp,diff,backing))

 def test_usa_rank_and_audio_unchanged(self):
  data= C.load()
  keys={f"{r['source']}:{r['sid']}:{ch}":1 for r in data['sources'] if (r['source'],r['sid']) in (('third',74),('usa',35)) for ch in r['charts']}
  self.assertIn('third:74:DPA',C.resolve(data,{k:v for k,v in keys.items()if k.startswith('third:')}))
  visible=C.resolve(data,keys)
  self.assertIn('usa:35:DPA',visible)
  self.assertNotIn('third:74:DPA',visible)
  self.assertEqual(C.canonical(data,'third:74:DPA'),C.canonical(data,'usa:35:DPA'))
  usa,fields,_=desc('usa-append.json',USA)
  self.assertEqual(hashlib.sha256(usa).hexdigest(),'1269e7cc6f95197f74b3b523878b6a4ea08d57ed64dfb22a9059051eb74e3a69')
  for diff in (0,1,2):
   self.assertEqual((select_sound(fields,1,diff),select_sound(fields,1,diff,True)),('/a/5c/5f','/a/85/12'))

if __name__=='__main__':unittest.main()
