"""Read the actual Linux GPU huge-page pool; never resize it here."""
import math
from pathlib import Path
def read_meminfo():
    return {x.split(":")[0]:int(x.split()[1]) for x in Path("/proc/meminfo").read_text().splitlines() if len(x.split())>1 and x.split()[1].isdigit()}
def snapshot(m=None):
    m=read_meminfo() if m is None else m
    pages=m["HugePages_Total"];free=m["HugePages_Free"];size=m["Hugepagesize"]
    if pages<=0 or size<=0 or not 0<=free<=pages:raise ValueError("Invalid actual huge-page pool")
    return {"pages":pages,"free_pages":free,"page_kib":size,"pool_gib":pages*size/1048576,"pool_free_gib":free*size/1048576,"reserved_pages":m.get("HugePages_Rsvd",0),"physical_gib":round(m["MemTotal"]/1048576,2),"host_available_gib":round(m["MemAvailable"]/1048576,2),"swap_kib":m.get("SwapTotal",0)}
def max_budget(pool,engine_total=None):
    n=pool["pool_gib"]
    if engine_total is not None:
        v=float(engine_total)
        if not math.isfinite(v) or v<=0:raise ValueError("Engine capacity not verified")
        n=min(n,v)
    # Native Studio displays and accepts tenths of GiB. Never round the maximum upwards.
    return math.floor(n*10)/10
def validate_budget(raw,pool,engine_total=None):
    n=float(raw);limit=max_budget(pool,engine_total)
    if not math.isfinite(n) or not 3<=n<=limit:raise ValueError("Custom GPU budget must be 3 to "+str(limit)+" GiB")
    return n
def available_for_job(pool,min_host_kib):
    return pool["free_pages"]==pool["pages"] and pool["reserved_pages"]==0 and pool["swap_kib"]==0 and pool["host_available_gib"]*1048576>=min_host_kib
