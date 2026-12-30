"""Print a read-only research inventory to stdout. No game or asset import needed.

Run from the project root with Python 3 and a C++20 compiler:
    python3 docs/future-scope/inventory.py > /tmp/lucid-doors.csv
Recheck Architecture::Ordinary, Replace, Plot::Street and DepthAt if the city changes.
The geometry is a plan estimate, not a traversal or collision test.
"""
import ast
from collections import Counter
import csv
import os
from pathlib import Path
import shlex
import struct
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "unreal/Source/LUCID"
# Read the data without executing the script, which would rebuild the artwork.
tree = ast.parse((ROOT / "unreal/Tools/block_prints.py").read_text())
shops = next(ast.literal_eval(n.value) for n in tree.body if isinstance(n, ast.Assign)
             and any(isinstance(t, ast.Name) and t.id == "shops" for t in n.targets))
zones = ("East Market", "North Heights", "Foundry East", "Southbank", "West End")
assert len(shops) == len(zones) and all(len(x) == 8 for x in shops)

# No UE dependency. Reuse actual policies where they are plain C++ and reproduce
# the allocation of the doorway from the renderer in centimetres.
code = r"""
#include "StreetPattern.h"
#include "Traffic.h"
#include "StreetResolution.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <cmath>
int main() {
    using namespace CityPlan;
    constexpr int dx[] = {1,0,-1,0}, dy[] = {0,1,0,-1};
    std::cout << std::fixed << std::setprecision(3);
    int imported=0, generated=0;
    for (int i=-Span; i<Span; ++i) for (int j=-Span; j<Span; ++j) {
        // CourtKit::Row/Column, West End row houses and reserved landmarks.
        if (Reserve(i,j)!=Use::Standard || (i==8 && j==-1) || (i==0 && j==-9)) continue;
        if (ImportedBuilding(i,j) && (ImportedWalk(i,j) || i==1 || (j==4 && (i==0 || i==-1)))) {
            ++imported;
            continue;
        }
        ++generated;
        for (int k=0;k<4;++k) {
            const auto f=StreetPattern::Side(i,j,k);
            const int count=StreetPattern::Bays(i,j,k);
            const int entry=count/2;
            const double along=StreetPattern::EntryOffset(count);
            const auto x=[&](double radial){return North(i)+dx[k]*radial-dy[k]*along;};
            const auto y=[&](double radial){return East(j)+dy[k]*radial+dx[k]*along;};
            // Door pane at 2685 + 4. Candidate standing point 1.36 m in
            // front, under the flat 1.94 m canopy, on the pavement.
            const double X=x(2825), Y=y(2825);
            const double radius=std::max(std::abs(X),std::abs(Y));
            const double edge=std::min(std::abs(std::remainder(X-NorthOffset,Pitch)),
                                       std::abs(std::remainder(Y,Pitch)));
            const int valid=radius<=Limit && edge<=1250 && !Southbank::OpenWater(X,Y);
            std::cout << i << ' ' << j << ' ' << k << ' ' << entry << ' ' << f.Area << ' '
                      << f.Address << ' ' << f.Shop(entry) << ' ' << x(2689)/100 << ' '
                      << y(2689)/100 << ' ' << X/100 << ' ' << Y/100 << ' ' << valid
                      << ' ' << (radius<=31750) << ' ' << District(X,Y) << '\n';
        }
    }
    std::cerr << generated << " generated plots, " << imported << " retained plots\n";
    for (int h=0;h<Roads::HubCount;++h) {
        auto node=Roads::Hubs[h];
        auto count=Street::Flow::Legs(h);
        Street::Car bus;
        bus.Service=h;
        std::cerr << Fleet::Models[Fleet::Bus+h].Name << ": ";
        for(int leg=0;leg<count;++leg) {
            int d=Street::Flow::ServiceDirection(h,leg);
            if(!Roads::Link(node,d)) return 2;
            bus.Leg=leg;
            std::cerr << '(' << node.I << ',' << node.J << ')' << (bus.Bay()>0?"* ":" ");
            node=node.Next(d);
        }
        if(node.Index()!=Roads::Hubs[h].Index()) return 3;
        std::cerr << "(loop, * = service bay)\n";
    }
    // Synthetic sensitivity check only. All samples in one row are equal.
    for (double wall:{1000./30.,1000./40.,1000./60.,1000./75.}) {
        for (double gpu:{12.,0.}) {
            FStreetResolution r;
            r.Reset(1920,1080,112.5f);
            for (int frame=0;frame<300;++frame) r.Sample(wall,gpu,true);
            std::cerr << "wall " << wall << " GPU " << gpu << " => " << r.Scale
                      << "% " << (r.Mode==FStreetResolution::Quality::Balanced?"balanced":
                        r.Mode==FStreetResolution::Quality::High?"high":"reduced") << '\n';
        }
    }
}
"""
with tempfile.TemporaryDirectory() as temp:
    app = Path(temp) / "enumerate"
    cmd = [*shlex.split(os.environ.get("CXX", "c++")), "-std=c++20", "-I", str(SOURCE),
           "-x", "c++", "-", "-o", str(app)]
    subprocess.run(cmd, input=code, text=True, check=True)
    result = subprocess.run([str(app)], stdout=subprocess.PIPE, check=True, text=True)

out = csv.writer(sys.stdout, lineterminator="\n")
out.writerow(("i", "j", "face", "entry_bay", "district", "number", "business", "category",
              "pane_n_m", "pane_e_m", "stand_n_m", "stand_e_m", "in_grid", "has_depth",
              "stand_district"))
seen = set()
keys, districts, plots = Counter(), Counter(), Counter()
with_depth = mismatch = 0
for line in result.stdout.splitlines():
    fields = line.split()
    i, j, face, entry, area, number, shop = map(int, fields[:7])
    assert (i,j,face) not in seen and area == shop//8
    seen.add((i,j,face))
    point_area = int(fields[-1])
    name, category = shops[area][shop%8]
    out.writerow((i,j,"NESW"[face],entry,zones[area],number,name,category,
                  *fields[7:-1],zones[point_area]))
    if int(fields[11]):
        districts[zones[area]] += 1
        keys[(zones[area], number, name)] += 1
        plots[i,j] += 1
        mismatch += (point_area != area)
        with_depth += int(fields[12])
print("Candidate counts", districts, "plots", len(plots), "name multiplicities",
      Counter(keys.values()), "zone mismatches", mismatch, "with depth", with_depth, file=sys.stderr)

# The three actual gauge locations in Survey.cpp are exact 5 m cell centres.
# Frame 24 is 12:00 and frame 30 is 15:00 in the separate storm recording.
depths = (ROOT / "unreal/Content/Survey/depths.bin").read_bytes()
assert len(depths)==2*31*128*128*4
for label,north,east in (("East Market",-32.5,22.5),("West Station",47.5,-22.5),
                         ("Harbor Exchange",127.5,17.5)):
    v,u = 63.5-north/5, 63.5+east/5
    assert v.is_integer() and u.is_integer()
    values=[]
    for f in (24,30):
        for layout in (0,1):
            sample=(31*layout+f)*128*128+int(v)*128+int(u)
            values.append(round(struct.unpack_from("<f",depths,sample*4)[0]*1000,2))
    print(label, "mm for raised / level at 12 and 15 minutes", values, file=sys.stderr)
