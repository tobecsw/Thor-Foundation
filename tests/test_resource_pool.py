import unittest,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"foundation"))
from resource_pool import snapshot,max_budget,validate_budget,available_for_job
class PoolTests(unittest.TestCase):
 def pool(self,g,free=None,size=2048):
  return snapshot(dict(HugePages_Total=int(g*1048576/size),HugePages_Free=int((g if free is None else free)*1048576/size),Hugepagesize=size,MemTotal=60108*1024,MemAvailable=6500*1024,SwapTotal=0))
 def test_dynamic_capacities(self):
  for g in (16,32,40,45,50,52):
   with self.subTest(g=g):
    p=self.pool(g)
    self.assertEqual(max_budget(p,g),g)
    self.assertEqual(validate_budget(g,p,g),g)
    with self.assertRaises(ValueError):validate_budget(g+0.1,p,g)
 def test_engine_limit(self):
  self.assertEqual(max_budget(self.pool(50),48.75),48.7)
 def test_busy_not_permanent_cap(self):
  p=self.pool(50,20)
  self.assertEqual(max_budget(p),50)
  self.assertFalse(available_for_job(p,2500*1024))
 def test_page_size(self):
  self.assertEqual(max_budget(self.pool(50,size=1048576)),50)
 def test_nonfinite(self):
  for n in (float("nan"),float("inf"),-1):
   with self.assertRaises(ValueError):validate_budget(n,self.pool(45))
