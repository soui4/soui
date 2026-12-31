"""Offline contracts for gallery resources; runtime control checks live in fun_test.

Run directly with Python 3. No image libraries or generated snapshots are needed.
"""

from __future__ import annotations

import math
import re
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

UIRES = Path(__file__).resolve().parent / "uires"
SKIN_ATTRIBUTES = {
    "skin", "ncskin", "tabskin", "btnskin", "focusskin", "itemskin", "checkskin",
    "sepskin", "arrowskin", "headerskin", "sbskin", "bandskin", "bkgndskin",
    "trackskin", "posskin", "filledskin", "iconskin", "toggleskin", "branchskin",
    "captionskin", "closebtnskin", "thumbskin", "lineskin",
    "skinforce", "prevskin", "nextskin", "dayskin", "weekskin", "upskin", "downskin",
    "sortskin", "dockbtnskin", "dropArrowSkin".casefold(),
}
COLOR_REFERENCE = re.compile(r"@color/([A-Za-z0-9_.-]+)")
SVG_NS = "http://www.w3.org/2000/svg"
REQUIRED_ENTRIES = {
    ("layout", "gallery"): "xml/gallery.xml",
    ("layout", "gallery_dialog"): "xml/dialog.xml",
    ("uidef", "xml_init"): "uidef/init.xml",
    ("values", "fluent_light"): "values/fluent_light.xml",
    ("values", "fluent_dark"): "values/fluent_dark.xml",
    ("values", "theme_color_light"): "values/theme_color_light.xml",
    ("values", "theme_color_dark"): "values/theme_color_dark.xml",
}


def indexed_resources() -> dict[tuple[str, str], Path]:
    entries: dict[tuple[str, str], Path] = {}
    root = ET.parse(UIRES / "uires.idx").getroot()
    for group in root:
        for entry in group:
            name, relative = entry.get("name", ""), entry.get("path", "")
            if not name or not relative:
                raise AssertionError(f"Unnamed or pathless index entry in {group.tag}")
            key = (group.tag.casefold(), name.casefold())
            if key in entries:
                raise AssertionError(f"Duplicate resource ID: {key}")
            path = (UIRES / relative.replace("\\", "/")).resolve()
            if not path.is_relative_to(UIRES.resolve()):
                raise AssertionError(f"Resource path escapes gallery uires: {relative}")
            if not path.is_file():
                raise AssertionError(f"Missing indexed resource {key}: {path}")
            entries[key] = path
    if not entries:
        raise AssertionError("Resource index is empty")
    return entries


def unique_named_nodes(root: ET.Element) -> dict[str, ET.Element]:
    named: dict[str, ET.Element] = {}
    for node in root:
        name = node.get("name", "")
        if not name:
            raise AssertionError(f"Unnamed {node.tag} definition")
        if name in named:
            raise AssertionError(f"Duplicate definition: {name}")
        named[name] = node
    return named


def svg_extent(root: ET.Element) -> tuple[float, float]:
    def dimension(value: str | None) -> float:
        if value is None:
            raise AssertionError("SVG width and height must be explicit")
        match = re.fullmatch(r"([0-9]+(?:\.[0-9]+)?)(?:px)?", value)
        if not match:
            raise AssertionError(f"Unsupported SVG extent: {value}")
        result = float(match.group(1))
        if not math.isfinite(result) or result <= 0:
            raise AssertionError(f"Invalid SVG extent: {value}")
        return result

    return dimension(root.get("width")), dimension(root.get("height"))


class GalleryResourceContracts(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.entries = indexed_resources()
        cls.skins: dict[str, dict[str, ET.Element]] = {}
        cls.tokens: dict[str, dict[str, str]] = {}
        for variant in ("light", "dark"):
            skin_root = ET.parse(cls.entries[("values", f"fluent_{variant}")]).getroot()
            if skin_root.tag != "skin":
                raise AssertionError(f"Missing skin root in {variant} theme")
            cls.skins[variant] = unique_named_nodes(skin_root)
            colors = ET.parse(cls.entries[("values", f"theme_color_{variant}")]).getroot().find("color")
            if colors is None:
                raise AssertionError(f"Missing color definitions in {variant} theme")
            tokens: dict[str, str] = {}
            for node in colors:
                if node.tag in tokens:
                    raise AssertionError(f"Duplicate {variant} color token: {node.tag}")
                value = node.get("value", "")
                if not value:
                    raise AssertionError(f"Empty {variant} color token: {node.tag}")
                tokens[node.tag] = value
            cls.tokens[variant] = tokens

    def test_index_contains_entry_points_and_every_xml_parses(self) -> None:
        for key, relative in REQUIRED_ENTRIES.items():
            with self.subTest(resource=key):
                self.assertIn(key, self.entries)
                self.assertEqual(self.entries[key], (UIRES / relative).resolve())
        for key, path in self.entries.items():
            if path.suffix.casefold() == ".xml":
                with self.subTest(resource=key):
                    ET.parse(path)

    def test_svg_resources_are_real_local_vector_documents(self) -> None:
        svg_resources = {key: path for key, path in self.entries.items() if key[0] == "svg"}
        self.assertTrue(svg_resources, "The gallery must ship vector resources")
        visible_primitives = {"path", "rect", "circle", "ellipse", "line", "polygon", "polyline", "text"}
        for key, path in svg_resources.items():
            with self.subTest(resource=key):
                root = ET.parse(path).getroot()
                self.assertEqual(root.tag, f"{{{SVG_NS}}}svg")
                svg_extent(root)
                view_box = [float(value) for value in root.get("viewBox", "").replace(",", " ").split()]
                self.assertEqual(len(view_box), 4)
                self.assertTrue(all(math.isfinite(value) for value in view_box))
                self.assertGreater(view_box[2], 0)
                self.assertGreater(view_box[3], 0)
                nodes = list(root.iter())
                self.assertTrue(any(node.tag.rsplit("}", 1)[-1] in visible_primitives for node in nodes))
                for node in nodes:
                    tag = node.tag.rsplit("}", 1)[-1]
                    self.assertNotIn(tag, {"script", "foreignObject", "image"})
                    for attribute, value in node.attrib.items():
                        if attribute.rsplit("}", 1)[-1] == "href":
                            self.assertTrue(value.startswith("#"), "SVG assets must not depend on remote files")

    def test_both_themes_share_skin_and_token_names_but_not_surface_colors(self) -> None:
        self.assertTrue(self.skins["light"])
        self.assertTrue(self.tokens["light"])
        self.assertEqual(set(self.skins["light"]), set(self.skins["dark"]))
        self.assertEqual(set(self.tokens["light"]), set(self.tokens["dark"]))
        for token in ("fluent_window_bg", "fluent_card_bg", "fluent_text", "fluent_text_secondary"):
            with self.subTest(token=token):
                self.assertIn(token, self.tokens["light"])
                self.assertIn(token, self.tokens["dark"])
                self.assertNotEqual(self.tokens["light"][token], self.tokens["dark"][token])
        # SOUI-created dropdowns and RichEdit menus also use the active palette.
        for token in ("thm_color", "thm_border", "thm_txt_normal", "thm_txt_hover", "thm_txt_push", "thm_txt_disable"):
            self.assertIn(token, self.tokens["light"])
            self.assertIn(token, self.tokens["dark"])

    def test_layout_and_default_style_references_resolve_in_both_palettes(self) -> None:
        init = ET.parse(self.entries[("uidef", "xml_init")]).getroot()
        style_root = init.find("style")
        self.assertIsNotNone(style_root)
        styles = unique_named_nodes(style_root)
        skin_references: set[str] = set()
        color_references: set[str] = set()
        documents = [init]
        for key, path in self.entries.items():
            if key[0] in {"layout", "smenu"}:
                documents.append(ET.parse(path).getroot())
        for document in documents:
            # Host-private styles override defaults only within their SOUI
            # layout. A style in gallery.xml must not leak into dialog.xml.
            scoped_styles = dict(styles)
            private_styles = document.find("style")
            if document is not init and private_styles is not None:
                scoped_styles.update(unique_named_nodes(private_styles))
            for node in document.iter():
                for attribute, value in node.attrib.items():
                    if attribute.casefold() in SKIN_ATTRIBUTES and value.strip():
                        skin_references.add(value.strip())
                    color_references.update(COLOR_REFERENCE.findall(value))
                if node.text:
                    color_references.update(COLOR_REFERENCE.findall(node.text))
                if node.get("class"):
                    self.assertIn(node.get("class"), scoped_styles, f"Undefined style on {node.tag}: {node.get('name')}")
        self.assertTrue(skin_references)
        self.assertTrue(color_references)
        for variant in ("light", "dark"):
            with self.subTest(theme=variant):
                self.assertFalse(skin_references - set(self.skins[variant]), "Missing themed skins")
                self.assertFalse(color_references - set(self.tokens[variant]), "Missing semantic color tokens")

    def test_all_skin_sources_are_indexed_and_have_compatible_state_atlases(self) -> None:
        for variant, skins in self.skins.items():
            for name, skin in skins.items():
                source = skin.get("src")
                if not source:
                    continue
                with self.subTest(theme=variant, skin=name):
                    resource_type, separator, resource_name = source.partition(":")
                    self.assertTrue(separator, "Skin source must be a resource ID")
                    key = (resource_type.casefold(), resource_name.casefold())
                    self.assertIn(key, self.entries)
                    if key[0] != "svg":
                        continue
                    svg = ET.parse(self.entries[key]).getroot()
                    width, height = svg_extent(svg)
                    states = int(skin.get("states", "1"))
                    self.assertGreater(states, 0)
                    extent = height if skin.get("vertical", "0").casefold() in {"1", "true"} else width
                    self.assertGreaterEqual(extent / states, 1)
                    self.assertAlmostEqual(extent / states, round(extent / states), msg="State cells must not divide a vector pixel")

    def test_combo_dropdowns_request_translucency_at_creation(self) -> None:
        # The fluent chrome paints a per-pixel-alpha shadow around combo dropdowns.
        # Translucency has to be requested in the init XML because Linux cannot
        # switch an existing window to an ARGB visual when SetTranslucent runs later.
        found = 0
        for key, path in self.entries.items():
            if key[0] != "layout":
                continue
            for combo in ET.parse(path).getroot().iter():
                if combo.tag not in {"combobox", "comboview"}:
                    continue
                for node in combo.findall("dropdownStyle"):
                    found += 1
                    with self.subTest(resource=key, name=combo.get("name")):
                        self.assertIn(node.get("translucent", "").casefold(), {"1", "true"})
        self.assertTrue(found, "The gallery must exercise combo dropdowns")

    def test_primary_secondary_and_navigation_offer_all_four_interaction_states(self) -> None:
        for variant in ("light", "dark"):
            for name in ("fluent_btn_primary", "fluent_btn_secondary", "gallery_nav", "gallery_nav_selected"):
                with self.subTest(theme=variant, skin=name):
                    self.assertIn(name, self.skins[variant])
                    skin = self.skins[variant][name]
                    self.assertEqual(skin.get("states"), "4", "normal/hover/pressed/disabled must all be authored")
                    if skin.tag == "colorrect":
                        self.assertTrue(all(skin.get(state) for state in ("normal", "hover", "push", "disable")))
                    else:
                        self.assertTrue(skin.get("src"))


    def test_selection_controls_support_pointer_and_switch_growth_states(self) -> None:
        init = ET.parse(self.entries[("uidef", "xml_init")]).getroot()
        objattr = init.find("objattr")
        for tag in ("radio", "check", "toggle", "switch"):
            with self.subTest(control=tag):
                self.assertEqual(objattr.find(tag).get("cursor"), "hand")
        switch = objattr.find("switch")
        self.assertGreater(float(switch.get("hoverScale", "1")), 1.0)
        self.assertEqual(switch.get("trackStates"), "1")
        for variant in ("light", "dark"):
            with self.subTest(theme=variant):
                track = self.skins[variant]["gallery_switch_track"]
                self.assertEqual(track.get("states"), "8")
                self.assertEqual(track.get("checkAsPushdown"), "0")
                svg = ET.parse(self.entries[("svg", f"gallery_{variant}_gallery_switch_thumb")]).getroot()
                for state in ("state2", "state6"):
                    group = next(node for node in svg if node.get("id") == state)
                    shape = list(group)[0]
                    self.assertTrue(shape.tag.endswith("rect"))
                    self.assertGreater(float(shape.get("width")), float(shape.get("height")))


    def test_radio_checked_hover_grows_dot_and_deepens_ring(self) -> None:
        for variant, resource in (("dark", "fd_radio"), ("light", "fl_radio")):
            with self.subTest(theme=variant):
                svg = ET.parse(self.entries[("svg", resource)]).getroot()
                states = {group.get("id"): list(group) for group in svg if group.tag.endswith("g")}
                for state in ("state4", "state5", "state6"):
                    self.assertEqual(len(states[state]), 2)
                fills = {state: states[state][0].get("fill") for state in ("state4", "state5", "state6")}
                self.assertEqual(fills["state4"], self.tokens[variant]["gallery_switch_on"])
                self.assertEqual(fills["state5"], self.tokens[variant]["gallery_switch_on_hover"])
                self.assertEqual(fills["state6"], self.tokens[variant]["gallery_switch_on_pressed"])
                radii = [float(states[state][1].get("r")) for state in ("state4", "state5", "state6")]
                self.assertGreater(radii[1], radii[0])
                self.assertEqual(radii[0], radii[2])
        init = ET.parse(self.entries[("uidef", "xml_init")]).getroot()
        radio = init.find("objattr/radio")
        self.assertEqual(radio.get("checkedColor"), "@color/gallery_switch_on")
        self.assertEqual(radio.get("checkedHoverColor"), "@color/gallery_switch_on_hover")
        self.assertEqual(radio.get("checkedPressedColor"), "@color/gallery_switch_on_pressed")
        self.assertEqual(radio.get("dotColor"), "@color/fluent_on_accent")
        self.assertEqual(radio.get("dotRadius"), "4")
        self.assertEqual(radio.get("dotHoverRadius"), "5")

    def test_slider_thumb_press_shrinks_with_palette_and_radii(self) -> None:
        init = ET.parse(self.entries[("uidef", "xml_init")]).getroot()
        slider = init.find("objattr/sliderbar")
        self.assertIsNotNone(slider)
        self.assertEqual(slider.get("thumbBgColor"), "@color/fluent_card_bg")
        self.assertEqual(slider.get("thumbBorderColor"), "@color/gallery_stroke")
        self.assertEqual(slider.get("thumbColor"), "@color/fluent_accent")
        self.assertEqual(slider.get("thumbHoverColor"), "@color/fluent_accent_hover")
        self.assertEqual(slider.get("thumbPressedColor"), "@color/fluent_accent_pressed")
        self.assertEqual(slider.get("thumbDisableColor"), "@color/fluent_text_disabled")
        self.assertEqual(slider.get("thumbDotRadius"), "5")
        self.assertEqual(slider.get("thumbDotHoverRadius"), "6")
        self.assertEqual(slider.get("thumbDotPressedRadius"), "4")
        for variant in ("dark", "light"):
            with self.subTest(theme=variant):
                resource = self.entries[("svg", f"gallery_{variant}_gallery_slider_thumb")]
                svg = ET.parse(resource).getroot()
                frames = list(svg)
                self.assertEqual(len(frames), 4)
                radii = [float(list(frame)[1].get("r")) for frame in frames]
                self.assertEqual(radii, [5.0, 6.0, 4.0, 5.0])
                fills = [list(frame)[1].get("fill") for frame in frames]
                self.assertEqual(fills, [
                    self.tokens[variant]["fluent_accent"],
                    self.tokens[variant]["fluent_accent_hover"],
                    self.tokens[variant]["fluent_accent_pressed"],
                    self.tokens[variant]["fluent_text_disabled"],
                ])
                outer = list(frames[0])[0]
                self.assertEqual(outer.get("fill"), self.tokens[variant]["fluent_card_bg"])
                self.assertEqual(outer.get("stroke"), self.tokens[variant]["gallery_stroke"])

    def test_spinner_is_drawn_in_code_without_svg_or_bitmap_assets(self) -> None:
        for variant in ("dark", "light"):
            with self.subTest(theme=variant):
                self.assertNotIn("gallery_spinner", self.skins[variant])
                self.assertNotIn(("svg", f"gallery_{variant}_gallery_spinner"), self.entries)
                self.assertFalse((UIRES / f"svg/gallery/{variant}/gallery_spinner.svg").exists())
        gallery = ET.parse(self.entries[("layout", "gallery")]).getroot()
        animate = next(n for n in gallery.iter() if n.get("name") == "sample_animateimg")
        self.assertEqual(animate.tag, "animateimg")
        self.assertIsNone(animate.get("skin"))
        self.assertEqual(animate.get("colorTrack"), "@color/gallery_stroke")
        self.assertEqual(animate.get("colorAccent"), "@color/fluent_accent")
        self.assertEqual(animate.get("period"), "1000")
        card_texts = [node.get("text", "") for node in gallery.iter() if node.tag == "text"]
        self.assertIn("Code-drawn spinner", card_texts)
        self.assertTrue(any("no SVG or bitmap frames" in text for text in card_texts))
        self.assertTrue(any("painted directly with theme color tokens" in text for text in card_texts))
        self.assertFalse(any("static SVG" in text for text in card_texts))

    def test_focused_input_caret_uses_theme_text_color(self) -> None:
        init = ET.parse(self.entries[("uidef", "xml_init")]).getroot()
        caret = init.find("caret")
        self.assertIsNotNone(caret)
        self.assertEqual(caret.get("color"), "@color/fluent_text")
        for variant in ("light", "dark"):
            with self.subTest(theme=variant):
                token = self.tokens[variant]["fluent_text"]
                expected = "#FFFFFF" if variant == "dark" else "#1B1B1B"
                self.assertEqual(token, expected)

    def test_focused_input_uses_fill_with_bottom_accent_underline(self) -> None:
        expected = {
            "dark": ("fd_edit_focus", "#252525", "#3A3A3A", "#60CDFF"),
            "light": ("fl_edit_focus", "#FFFFFF", "#E5E5E5", "#0067C0"),
        }
        for variant, (resource, fill, border, accent) in expected.items():
            with self.subTest(theme=variant):
                svg = ET.parse(self.entries[("svg", resource)]).getroot()
                primitives = list(svg.iter())
                outline = next(node for node in primitives if node.tag.endswith("rect"))
                underline = next(node for node in primitives if node.tag.endswith("path"))
                self.assertEqual(outline.get("fill"), fill)
                self.assertEqual(outline.get("stroke"), border)
                self.assertEqual(underline.get("fill"), accent)
                self.assertTrue(underline.get("d", "").strip().endswith("Z"))

    def test_combobox_uses_dedicated_fill_chevron_and_inset_item_skin(self) -> None:
        init = ET.parse(self.entries[("uidef", "xml_init")]).getroot()
        combo_defaults = init.find("objattr/combobox")
        self.assertIsNotNone(combo_defaults)
        self.assertEqual(combo_defaults.get("skin"), "gallery_combo")
        self.assertEqual(combo_defaults.get("btnSkin"), "gallery_combo_chevron")
        self.assertEqual(combo_defaults.get("drawFocusRect"), "0")
        self.assertEqual(combo_defaults.get("padding"), "12dp,0,12dp,0")
        combo_view_defaults = init.find("objattr/comboview")
        self.assertIsNotNone(combo_view_defaults)
        self.assertEqual(combo_view_defaults.get("skin"), "gallery_combo")
        self.assertEqual(combo_view_defaults.get("btnSkin"), "gallery_combo_chevron")
        self.assertEqual(combo_view_defaults.get("drawFocusRect"), "0")
        self.assertEqual(combo_view_defaults.get("padding"), "12dp,0,12dp,0")
        for variant in ("light", "dark"):
            with self.subTest(theme=variant):
                field = self.skins[variant]["gallery_combo"]
                self.assertEqual(field.tag, "imgframe")
                self.assertEqual(field.get("states"), "4")
                self.assertEqual(field.get("margin"), "5,5,5,5")
                chevron = self.skins[variant]["gallery_combo_chevron"]
                self.assertEqual(chevron.tag, "imglist")
                self.assertEqual(chevron.get("states"), "3")
                item = self.skins[variant]["gallery_combo_item"]
                self.assertEqual(item.tag, "imgframe")
                self.assertEqual(item.get("states"), "4")
                self.assertEqual(item.get("margin"), "14,6,8,6")
                prefix = f"gallery_{variant}_"
                field_svg = ET.parse(self.entries[("svg", prefix + "gallery_combo")]).getroot()
                self.assertEqual(len([g for g in field_svg if g.get("id")]), 4)
                chevron_svg = ET.parse(self.entries[("svg", prefix + "gallery_combo_chevron")]).getroot()
                self.assertEqual(len(chevron_svg.findall(f"{{{SVG_NS}}}g")), 3)
                item_svg = ET.parse(self.entries[("svg", prefix + "gallery_combo_item")]).getroot()
                groups = {g.get("id"): list(g) for g in item_svg if g.get("id")}
                self.assertEqual(len(groups["state1"]), 1)
                self.assertEqual(len(groups["state2"]), 2)
                self.assertEqual(groups["state2"][1].get("fill"), self.tokens[variant]["fluent_accent"])
        gallery = ET.parse(self.entries[("layout", "gallery")]).getroot()
        for sample in ("sample_combo", "sample_combo_edit", "sample_comboview"):
            node = next(n for n in gallery.iter() if n.get("name") == sample)
            self.assertEqual(node.get("size"), "320dp,32dp", sample)
        for sample in ("sample_combo", "sample_combo_edit"):
            node = next(n for n in gallery.iter() if n.get("name") == sample)
            liststyle = node.find("liststyle")
            self.assertIsNotNone(liststyle, sample)
            self.assertEqual(liststyle.get("itemSkin"), "gallery_combo_item")
            self.assertEqual(liststyle.get("text-x"), "20dp")
            self.assertEqual(liststyle.get("itemHeight"), "32dp")
        comboview = next(n for n in gallery.iter() if n.get("name") == "sample_comboview")
        self.assertEqual(comboview.get("drawFocusRect"), "0")
        template = comboview.find("listStyle/template")
        self.assertEqual(template.get("skin"), "gallery_combo_item")
        editable = next(n for n in gallery.iter() if n.get("name") == "sample_combo_edit")
        self.assertEqual(editable.find("editStyle").get("padding"), "12dp,0,12dp,0")

    def test_gallery_scrollview_smooth_scroll_and_scrollbar_arrow_states(self) -> None:
        init = ET.parse(self.entries[("uidef", "xml_init")]).getroot()
        scrollview = init.find("objattr/scrollview")
        self.assertIsNotNone(scrollview)
        self.assertEqual(scrollview.get("smoothScroll"), "1")
        self.assertEqual(scrollview.get("wheelLines"), "5")
        for variant, resource in (("dark", "fd_scrollbar"), ("light", "fl_scrollbar")):
            with self.subTest(theme=variant):
                skin = self.skins[variant]["_skin.sys.scrollbar"]
                self.assertEqual(skin.get("hasarrow"), "1")
                svg = ET.parse(self.entries[("svg", resource)]).getroot()
                groups = {group.get("id"): group for group in svg if group.get("id")}
                for part in ("v_up", "v_down", "h_left", "h_right"):
                    for state in ("normal", "disabled"):
                        self.assertEqual(len(list(groups[f"{part}_{state}"])), 0,
                                         f"{part}_{state} arrow must stay hidden at rest")
                    for state in ("hover", "pressed"):
                        arrows = list(groups[f"{part}_{state}"])
                        self.assertEqual(len(arrows), 1, f"Missing {part}_{state} arrow")
                        self.assertTrue(arrows[0].tag.endswith("path"))
                        self.assertEqual(arrows[0].get("fill"), self.tokens[variant]["fluent_text"])
                        path = arrows[0].get("d", "").strip()
                        self.assertTrue(path.endswith("Z"),
                                        "Scrollbar arrows must be filled triangles, not chevrons")
                        self.assertIn("Q", path, "Scrollbar triangle corners must be rounded")
                for axis in ("v", "h"):
                    normal = list(groups[f"{axis}_thumb_normal"])[0]
                    hover = list(groups[f"{axis}_thumb_hover"])[0]
                    width_key, thickness_key = ("width", "height") if axis == "h" else ("height", "width")
                    self.assertEqual(normal.get(thickness_key), "2")
                    self.assertEqual(hover.get(thickness_key), "6")
                    self.assertEqual(normal.get(width_key), "12")
                    self.assertEqual(hover.get(width_key), "12")
                    position, thickness = ("x", "width") if axis == "v" else ("y", "height")
                    self.assertEqual(
                        float(normal.get(position)) + float(normal.get(thickness)),
                        float(hover.get(position)) + float(hover.get(thickness)),
                        "hover expansion must keep the resting edge and widen toward the content",
                    )
                    rail = list(groups[f"{axis}_rail_hover"])[0]
                    self.assertEqual(rail.get("width"), "12")
                    self.assertEqual(rail.get("height"), "12")
                    self.assertNotIn(rail.get("fill"), (None, "none"))


class ResourceBuilderTests(unittest.TestCase):
    def test_stamp_only_updates_do_not_change_semantic_payload(self):
        from build_resources import resource_payload

        first = b"\xef\xbb\xbf//stamp:0000000000000001\r\nint sample = 4100;\r\n"
        second = first.replace(b"0000000000000001", b"0000000000000002")
        self.assertEqual(resource_payload(first), resource_payload(second))
        self.assertNotEqual(resource_payload(first), resource_payload(second.replace(b"4100", b"4101")))
        self.assertTrue(resource_payload(first).startswith(b"\xef\xbb\xbf"))


if __name__ == "__main__":
    unittest.main(verbosity=2)
