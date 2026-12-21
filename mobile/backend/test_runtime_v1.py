import tempfile,unittest
from pathlib import Path
from runtime_v1 import *
class RuntimeV1Tests(unittest.TestCase):
 def test_length(self):
  self.assertEqual(validate_content_length("4",8),4)
  for x in ("-1","x",None,"9"):
   with self.assertRaises(RequestError): validate_content_length(x,8)
 def test_json_rejects_ambiguous_payloads(self):
  for x in (b'{"operation":"a","operation":"b"}',b'{"operation":"a","v":NaN}',b'[]',b'\\xff'):
   with self.assertRaises((RequestError,ValueError)): strict_json_loads(x)
 def test_id_and_json_output(self):
  self.assertEqual(make_request_id("abc-1"),"abc-1")
  self.assertEqual(len(make_request_id("bad id")),24)
  with self.assertRaises(ValueError): json_encode({"x":float("nan")})
 def test_confined_atomic_io(self):
  with tempfile.TemporaryDirectory() as d:
   root=Path(d); p=root/"f"; atomic_write_bytes(p,b"ok",8)
   self.assertEqual(bounded_read(p,8),b"ok")
   self.assertEqual(resolve_workspace_path(root,"f"),p)
   with self.assertRaises(ValueError): resolve_workspace_path(root,"../escape",False)
   with self.assertRaises(ValueError): atomic_write_bytes(p,b"oversized",2)
 def test_bind_and_error(self):
  self.assertEqual(validate_loopback("127.0.0.1"),"127.0.0.1")
  with self.assertRaises(ValueError): validate_loopback("0.0.0.0")
  self.assertEqual(error_payload(RequestError("denied")),(400,{"error":"denied"}))
if __name__=="__main__": unittest.main()
