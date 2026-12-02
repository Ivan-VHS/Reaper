#!/usr/bin/env python3
"""Validate Reaper brand tokens, design map and visual assets."""
import json,re
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]; HEX=re.compile(r"^#[0-9A-Fa-f]{6}$")
def lum(h):
 rgb=[int(h[i:i+2],16)/255 for i in (1,3,5)]; rgb=[v/12.92 if v<=.04045 else ((v+.055)/1.055)**2.4 for v in rgb]
 return .2126*rgb[0]+.7152*rgb[1]+.0722*rgb[2]
def ratio(a,b):
 x,y=lum(a),lum(b); return (max(x,y)+.05)/(min(x,y)+.05)
def load(p): return json.loads((ROOT/p).read_text(encoding="utf-8"))
def main():
 b=load("docs/brand-system.v1.json"); d=load("docs/design-map.v1.json")
 assert b["schema"]=="ivhs.brand-system.v1" and d["schema"]=="ivhs.design-map.v1" and b["project"]==d["project"]=="Reaper"
 for mode in ("dark","light"):
  p=b["palette"][mode]; assert all(HEX.fullmatch(v) for v in p.values())
  assert ratio(p["text"],p["canvas"])>=4.5 and ratio(p["text"],p["surface"])>=4.5 and ratio(p["onBrand"],p["brand"])>=4.5 and ratio(p["focus"],p["canvas"])>=3
 assert len(d["surfaceMap"])>=4 and len(d["primaryJourney"]["steps"])>=4 and len(d["componentFamilies"])>=6
 for p in ("assets/identity/brand-lockup.svg","assets/identity/design-map.svg","assets/identity/tokens.css"): assert (ROOT/p).is_file()
 r=(ROOT/"README.md").read_text(encoding="utf-8"); assert "docs/BRAND_IDENTITY_V1.md" in r and "docs/DESIGN_MAP_V1.md" in r
 print("identity-map: PASS")
if __name__=="__main__": main()
