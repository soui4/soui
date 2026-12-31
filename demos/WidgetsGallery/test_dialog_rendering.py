"""Contracts for modal DPI scaling and GDI rounded-corner handling.

Visual pixel verification still requires a Windows desktop session; these
checks guard the wiring that the runtime regression depends on.
"""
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


class DialogRenderingContracts(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.main = (GALLERY / "MainDlg.cpp").read_text(encoding="utf-8-sig")
        cls.chrome = (GALLERY / "fluent" / "FluentWindowChrome.h").read_text(encoding="utf-8-sig")
        cls.picker = (ROOT / "SOUI" / "src" / "control" / "SDateTimePicker.cpp").read_text(encoding="utf-8-sig")

    def test_modal_dialogs_scale_with_the_window_dpi(self) -> None:
        for name in ("CDecisionDialog", "CNativePreviewDialog"):
            with self.subTest(dialog=name):
                inheritance = self.main[self.main.index(f"class {name}"):]
                inheritance = inheritance[:inheritance.index("{")]
                self.assertIn(f"SDpiHandler<{name}>", inheritance)
                maps = self.main[self.main.index(f"BEGIN_MSG_MAP_EX({name})"):]
                maps = maps[:maps.index("END_MSG_MAP()")]
                self.assertLess(maps.index(f"CHAIN_MSG_MAP(SDpiHandler<{name}>)"),
                                maps.index("MSG_WM_INITDIALOG(OnInitDialog)"))

    def test_native_child_dialog_clips_its_opaque_host_to_card_radius(self) -> None:
        native = self.main[self.main.index("class CNativePreviewDialog"):]
        native = native[:native.index("} // namespace")]
        self.assertIn("ApplyRoundedWindowRegion(*this)", function_body(native, "BOOL OnInitDialog"))
        scale = function_body(native, "void OnScaleChanged")
        self.assertIn("ApplyRoundedWindowRegion(*this)", scale)
        self.assertIn("CreateRoundRectRgn", self.chrome)
        self.assertIn("SetWindowRgn", self.chrome)
        # 17 source pixels is the 8px radius plus the 1px gallery_card stroke.
        self.assertIn("MulDiv(17, scale, 100)", self.chrome)
        # The region uses exclusive right/bottom edges matching the client rect;
        # expanding it by a pixel clips the rounded SVG border arc.
        self.assertIn("left + client.Width(), top + client.Height()", self.chrome)
        # Real child HWNDs require an opaque host on Windows.
        native_xml = ET.parse(GALLERY / "uires" / "xml" / "gallery_native.xml").getroot()
        self.assertEqual(native_xml.get("translucent"), "0")
        dialog_xml = ET.parse(GALLERY / "uires" / "xml" / "dialog.xml").getroot()
        self.assertEqual(dialog_xml.get("translucent"), "1")

    def test_native_child_dialog_presents_the_shared_shadow_skin(self) -> None:
        native = self.main[self.main.index("class CNativePreviewDialog"):]
        native = native[:native.index("} // namespace")]
        self.assertIn("FluentDemo::NonLayeredShadow m_shadow", native)
        for handler in ("OnScaleChanged", "OnShowWindow", "OnWindowPosChanged", "OnActivate", "OnDestroy"):
            self.assertIn(f"void {handler}(", native)
        self.assertIn('GETSKIN(L"fluent_popup_shadow", scale)', self.chrome)
        self.assertIn("UpdateLayeredWindow", self.chrome)
        self.assertIn("WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE", self.chrome)

    def test_caption_buttons_fill_height_and_use_square_backgrounds(self) -> None:
        for name in ("gallery.xml", "dialog.xml", "gallery_native.xml"):
            with self.subTest(layout=name):
                caption = ET.parse(GALLERY / "uires" / "xml" / name).getroot().find(".//caption")
                for button in caption.iter("imgbtn"):
                    self.assertEqual(button.get("size"), "46dp,48dp", button.get("name"))
        svg_root = GALLERY / "uires" / "svg" / "fluent"
        for theme, prefix in (("dark", "fd"), ("light", "fl")):
            with self.subTest(theme=theme):
                close = ET.parse(svg_root / theme / f"{prefix}_btn_close.svg").getroot()
                close_paths = [p.get("d", "") for p in close.iter() if p.tag.endswith("path")]
                self.assertTrue(any(d.startswith("M0,0 L40,0 C") and d.endswith("L46,48 L0,48 Z") for d in close_paths))
                for role in ("min", "max", "restore", "icon_theme"):
                    root = ET.parse(svg_root / theme / f"{prefix}_btn_{role}.svg").getroot()
                    rects = [r for r in root.iter() if r.tag.endswith("rect")]
                    self.assertTrue(any(r.get("width") == "46" and r.get("height") == "48"
                                        and r.get("x") == "0" and r.get("y") == "0"
                                        and r.get("rx") is None for r in rects), role)

    def test_datetime_popup_inherits_scale_and_uses_a_layered_surface(self) -> None:
        create = function_body(self.picker, "void SDateTimePicker::OnCreateDropDown")
        self.assertLess(create.index("SDispatchMessage(UM_SETSCALE, GetScale(), 0)"),
                        create.index("InsertChild(m_pCalendar)"))
        drop = function_body(self.picker, "void SDateTimePicker::DropDown")
        create_call = drop.index("m_pDropDownWnd->Create(rcPopup, 0)")
        transparent = drop.index("m_pDropDownWnd->SetTranslucent(TRUE)")
        show = drop.index("SWP_SHOWWINDOW")
        self.assertLess(create_call, transparent)
        self.assertLess(transparent, show)


if __name__ == "__main__":
    unittest.main(verbosity=2)
