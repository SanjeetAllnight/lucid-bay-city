"""Recompute the district storms on the 5 m survey grid, with raised building pads."""
from pathlib import Path
import numpy as np
from lucid.hydro import HydroConfig, simulate_flood

ROOT = Path(__file__).resolve().parents[1]
def district(raised):
    x, z = np.meshgrid((np.arange(128) - 63.5)*5, (np.arange(128) - 63.5)*5)
    dx = abs((x+40)%80-40)
    dz = abs((z-32.5+40)%80-40)
    edge = np.minimum(dx, dz)
    # 27 m half-blocks. Drain pitched roofs toward the nearest street.
    pads = np.where(edge>13, 1.6+.014*(edge-13),0.)
    walks = np.where(edge>=10, .105, 0.)
    crown = np.clip((9-abs(x))/6,0,1)
    return .002*x-.00055*z + pads+walks + raised*.32*crown*crown*(3-2*crown)

def generate():
    fields=[]
    for flag in (True,False):
        result=simulate_flood(district(flag), HydroConfig(5,5,900,60/3600000),save_interval_s=30)
        assert abs(result['mass_budget_error_m3'])<1e-6
        assert result['repaired_volume_m3']==0
        field=result['depth_history_m']
        fields.append(field)
        print(flag,result['final_volume_m3'],field.max(),flush=True)
        for z in [32.5,-47.5,-127.5]:
            print(z,[(x,round(float(field[-1,int(z/5+63.5),int(x/5+63.5)])*1000,1)) for x in np.arange(-27.5,28,5)])
    np.stack(fields).astype('<f4').tofile(ROOT/'game/city.bin')
if __name__=='__main__':
    generate()
