"""Contracts for the Rebar demo and its cached geometry."""
from pathlib import Path
import unittest
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
GALLERY = ROOT / "demos" / "WidgetsGallery"


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for index in range(opening, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[start:index + 1]
    raise AssertionError(f"unterminated function {signature}")


class RebarDemoContracts(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.main = ET.parse(GALLERY / "uires" / "xml" / "gallery.xml").getroot()
        cls.rebar_cpp = (ROOT / "SOUI" / "src" / "control" / "SRebar.cpp").read_text(encoding="utf-8-sig")

    def test_bands_have_visible_names_and_explain_the_handles(self) -> None:
        rebar = self.main.find(".//galleryrebar[@name='sample_rebar']")
        self.assertIsNotNone(rebar)
        self.assertEqual(rebar.get("size"), "-2,44dp")
        bands = rebar.findall("band")
        self.assertEqual([band.get("title") for band in bands], ["Search", "Tools"])
        for band, label in zip(bands, ("Search", "Tools")):
            child = band.find("window")
            self.assertIsNotNone(child)
            texts = [node.get("text") for node in child.iter("text")]
            self.assertIn(label, texts)
        self.assertIsNotNone(rebar.find(".//edit[@name='sample_rebar_edit']"))
        caption = next(node.get("text", "") for node in self.main.iter("text")
                       if "Dotted left grips" in node.get("text", ""))
        self.assertIn("right divider", caption)

    def test_scroll_offsets_and_dpi_changes_refresh_cached_band_geometry(self) -> None:
        offset = function_body(self.rebar_cpp, "void SRebar::OffsetWindow")
        self.assertIn("SWindow::OffsetWindow(dx, dy)", offset)
        self.assertIn("m_rcClient.OffsetRect(dx, dy)", offset)
        self.assertIn("m_bandRects[i].OffsetRect(dx, dy)", offset)
        scaled = function_body(self.rebar_cpp, "void SRebar::OnScaleChanged")
        self.assertIn("m_bands[i].width = 0", scaled)


if __name__ == "__main__":
    unittest.main(verbosity=2)
