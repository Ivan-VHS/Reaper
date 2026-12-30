from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from reaper.runtime import Interpreter


class NekoRuntimeTests(unittest.TestCase):
    def test_neko_namespace_is_available_in_treewalk_and_vm(self):
        for engine in ("treewalk", "vm"):
            with self.subTest(engine=engine), tempfile.TemporaryDirectory() as temporary:
                root = Path(temporary)
                image = root / "art.jpg"
                audio = root / "song.mp3"
                output = root / "packed.jpmp"
                image.write_bytes(b"image")
                audio.write_bytes(b"audio")
                source = (
                    f'make packed := neko.pack("{image}", "{audio}", "{output}")\n'
                    f'make valid := neko.verify("{output}").valid\n'
                    f'make mode := neko.inspect("{output}").compatibility_mode\n'
                    f'make extracted := neko.unpack("{output}", "{root / "unpacked"}")\n'
                    "make ext := neko.combine_extension(\"art.jpg\", \"song.mp3\")\n"
                )
                interpreter = Interpreter(output=lambda _line: None)
                interpreter.run(source, engine=engine)
                self.assertTrue(interpreter.globals.get("valid"))
                self.assertEqual(interpreter.globals.get("mode"), "IMAGE_WITH_AUDIO")
                self.assertEqual(interpreter.globals.get("ext"), "jpmp")
                extracted = interpreter.globals.get("extracted")
                self.assertTrue(Path(extracted["files"][0]).is_file())
                self.assertEqual(Path(extracted["files"][0]).read_bytes(), b"image")
                self.assertEqual(Path(extracted["files"][1]).read_bytes(), b"audio")


if __name__ == "__main__":
    unittest.main()
