"""Demo-local Fluent skin and objattr extensions for generate_assets.py.

Call add_skins once per theme with the generator's palette and callbacks, and
add_defaults with its objattr element before writing init.xml. Importing this
module does not generate files or change shared resources.
"""

import xml.etree.ElementTree as ET


def add_skins(colors, frame, skin, asset, svg):
    """Register horizontal SVG strips using SOUI's native state ordering."""
    card = colors["fluent_card_bg"]
    hover = colors["fluent_fill_hover"]
    pressed = colors["fluent_fill_pressed"]
    subtle = colors["gallery_subtle"]
    stroke = colors["gallery_stroke"]
    text = colors["fluent_text"]
    secondary = colors["fluent_text_secondary"]
    disabled = colors["fluent_text_disabled"]
    accent = colors["fluent_accent"]
    accent_hover = colors["fluent_accent_hover"]
    accent_pressed = colors["fluent_accent_pressed"]

    def outline(body, color):
        return (
            f'<g fill="none" stroke="{color}" stroke-width="1.6" '
            f'stroke-linecap="round" stroke-linejoin="round">{body}</g>'
        )

    def strip(name, width, height, bodies):
        frames = [
            f'<g id="state{index}" transform="translate({index * width},0)">{body}</g>'
            for index, body in enumerate(bodies)
        ]
        source = asset(name, svg(width * len(frames), height, "\n".join(frames)))
        skin("imglist", name, source, states=str(len(frames)),
             **({"checkAsPushdown": "0"} if len(frames) == 8 else {}))

    # SToggle is a skin-only button. Child text is supplied by the XML.
    # Do not map checked to pressed: these strips have eight distinct states.
    fills = (card, hover, pressed, subtle, subtle, hover, pressed, subtle)
    borders = (stroke,) * 4 + (accent, accent_hover, accent_pressed, stroke)
    cells = [
        f'<g transform="translate({index * 40},0)"><rect x="0.5" y="0.5" '
        f'width="39" height="39" rx="4" fill="{fill}" stroke="{border}"/></g>'
        for index, (fill, border) in enumerate(zip(fills, borders))
    ]
    skin("imgframe", "gallery_toggle", asset("gallery_toggle", svg(320, 40, "".join(cells))),
         states="8", margin="6,6,6,6", checkAsPushdown="0")

    # SSwitch draws the track through its eight state frames when trackStates is enabled.
    switch_fill = colors["gallery_switch_fill"]
    switch_fill_hover = colors["gallery_switch_fill_hover"]
    switch_fill_pressed = colors["gallery_switch_fill_pressed"]
    switch_on = colors["gallery_switch_on"]
    switch_on_hover = colors["gallery_switch_on_hover"]
    switch_on_pressed = colors["gallery_switch_on_pressed"]
    on_accent = colors["fluent_on_accent"]

    def switch_track(fill, border, border_opacity="1"):
        return (
            f'<rect x="1" y="1" width="44" height="19" rx="9.5" '
            f'fill="{fill}" stroke="{border}" stroke-opacity="{border_opacity}" '
            f'stroke-width="1.5"/>'
        )

    strip(
        "gallery_switch_track",
        46,
        21,
        [
            switch_track(switch_fill, secondary, "0.65"),
            switch_track(switch_fill_hover, secondary, "0.65"),
            switch_track(switch_fill_pressed, secondary, "0.65"),
            switch_track(switch_fill, disabled, "0.55"),
            switch_track(switch_on, switch_on),
            switch_track(switch_on_hover, switch_on_hover),
            switch_track(switch_on_pressed, switch_on_pressed),
            switch_track(switch_fill, disabled, "0.55"),
        ],
    )
    thumb_colors = (
        secondary,
        secondary,
        secondary,
        disabled,
        on_accent,
        on_accent,
        on_accent,
        disabled,
    )
    thumb_shapes = []
    for state, color in enumerate(thumb_colors):
        if state % 4 == 2:
            # Pressed/dragging thumb is a horizontal pill that can slide inside the track.
            thumb_shapes.append(f'<rect x="1.5" y="3.5" width="18" height="14" rx="7" fill="{color}"/>')
        else:
            radius = 7 if state % 4 == 1 else 6.5
            thumb_shapes.append(f'<circle cx="10.5" cy="10.5" r="{radius}" fill="{color}"/>')
    strip("gallery_switch_thumb", 21, 21, thumb_shapes)

    # Dedicated ComboBox skin set. Keep the shared fluent_edit field, drop button
    # and list-item skins untouched so only combo controls use these visuals.
    combo_fills = (
        colors["gallery_combo_fill"],
        colors["gallery_combo_fill_hover"],
        colors["gallery_combo_fill_pressed"],
        colors["gallery_combo_fill_disabled"],
    )
    combo_cells = "".join(
        f'<g id="state{index}" transform="translate({index * 24}, 0)">'
        f'<rect width="24" height="24" rx="4" fill="{fill}"/></g>'
        for index, fill in enumerate(combo_fills)
    )
    skin(
        "imgframe",
        "gallery_combo",
        asset("gallery_combo", svg(96, 24, combo_cells)),
        states="4",
        margin="5,5,5,5",
    )
    strip(
        "gallery_combo_chevron",
        16,
        48,
        [
            '<path d="M2.5 21.25 L8 26.75 L13.5 21.25" fill="none" '
            f'stroke="{color}" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/>'
            for color in (secondary, text, secondary)
        ],
    )
    combo_item_fill = hover
    combo_item_bodies = (
        '<rect width="36" height="32" fill="none"/>',
        f'<rect x="4" y="2" width="28" height="28" rx="4" fill="{combo_item_fill}"/>',
        f'<rect x="4" y="2" width="28" height="28" rx="4" fill="{combo_item_fill}"/>'
        f'<rect x="8" y="4" width="3" height="24" rx="1.5" fill="{accent}"/>',
        '<rect width="36" height="32" fill="none"/>',
    )
    combo_item_cells = "".join(
        f'<g id="state{index}" transform="translate({index * 36}, 0)">{body}</g>'
        for index, body in enumerate(combo_item_bodies)
    )
    skin(
        "imgframe",
        "gallery_combo_item",
        asset("gallery_combo_item", svg(144, 32, combo_item_cells)),
        states="4",
        margin="14,6,8,6",
    )

    arrow_colors = (secondary, text, accent_pressed, disabled)
    arrows = {
        "up": "m6 12 4-4 4 4",
        "down": "m6 8 4 4 4-4",
        "prev": "m12 6-4 4 4 4",
        "next": "m8 6 4 4-4 4",
    }
    for direction, path in arrows.items():
        strip(
            f"gallery_arrow_{direction}",
            20,
            20,
            [outline(f'<path d="{path}"/>', color) for color in arrow_colors],
        )

    # TreeCtrl indexes six frames directly, whereas TreeView's SToggle uses
    # normal/hover/push/disabled + four checked states. Never share the maps.
    strip(
        "gallery_tree_expander", 20, 20,
        [outline('<path d="' + ("m7 5 5 5-5 5" if state < 4 else "m5 7 5 5 5-5") + '"/>',
                 arrow_colors[state % 4]) for state in range(8)],
    )

    # SHeaderCtrl uses DrawByIndex: HDF_SORTUP is 0, HDF_SORTDOWN is 1.
    strip(
        "gallery_sort",
        16,
        16,
        [
            outline(f'<path d="{path}"/>', secondary)
            for path in ("m4 10 4-4 4 4", "m4 6 4 4 4-4")
        ],
    )

    # These are three icon indices (new/save/pin), not interaction states.
    toolbar_paths = (
        "M5 12h14M12 5v14",
        "M5 4h12l3 3v13H4V4ZM8 4v6h8V4M8 20v-6h8v6",
        "M8 4h8M9 4v6l-3 4v2h12v-2l-3-4V4M12 16v5",
    )
    strip(
        "gallery_toolbar_icons",
        24,
        24,
        [outline(f'<path d="{path}"/>', text) for path in toolbar_paths],
    )

    strip(
        "gallery_image_button",
        40,
        36,
        [
            f'<rect x="0.5" y="0.5" width="39" height="35" rx="4" '
            f'fill="{fill}" stroke="{stroke}" stroke-width="1"/>'
            + outline('<path d="M14 18h12M20 12v12"/>', color)
            for fill, color in zip(
                (card, hover, pressed, subtle), (text, text, secondary, disabled)
            )
        ],
    )

    # The gallery spinner is painted directly in GallerySpinner.h; no image
    # skin or SVG frame set is registered for it.
    # Solid geometry also stretches correctly into a horizontal split bar.
    strip(
        "gallery_separator",
        1,
        16,
        [
            f'<rect width="1" height="16" fill="{colors["fluent_divider"]}"/>',
        ],
    )


def add_defaults(objects):
    """Merge demo defaults in place without duplicating existing class nodes."""

    def update(tag, **attributes):
        node = next(
            (child for child in objects if child.tag.casefold() == tag.casefold()),
            None,
        )
        if node is None:
            node = ET.SubElement(objects, tag)
        for name, value in attributes.items():
            # SOUI attribute names are case-insensitive; avoid two spellings.
            for old_name in tuple(node.attrib):
                if old_name != name and old_name.casefold() == name.casefold():
                    del node.attrib[old_name]
            node.set(name, value)

    text = {
        "colorText": "@color/fluent_text",
        "colorTextHover": "@color/fluent_text",
        "colorTextPush": "@color/fluent_text_secondary",
        "colorTextDisable": "@color/fluent_text_disabled",
    }
    # Do not set imgbtn's skin: caption buttons provide their own skins.
    update("imgbtn", **text)
    # Continuous eased wheel scrolling for gallery pages and sidebar.
    update("scrollview", smoothScroll="1", wheelLines="5")
    update(
        "radio",
        cursor="hand",
        checkedColor="@color/gallery_switch_on",
        checkedHoverColor="@color/gallery_switch_on_hover",
        checkedPressedColor="@color/gallery_switch_on_pressed",
        dotColor="@color/fluent_on_accent",
        dotRadius="4",
        dotHoverRadius="5",
    )
    update("check", cursor="hand")
    update("combobox", skin="gallery_combo", btnSkin="gallery_combo_chevron", padding="12dp,0,12dp,0", drawFocusRect="0")
    update("comboview", skin="gallery_combo", btnSkin="gallery_combo_chevron", padding="12dp,0,12dp,0", drawFocusRect="0")
    update("toggle", skin="gallery_toggle", focusSkin="gallery_focus", cursor="hand")
    update(
        "switch",
        skin="gallery_switch_track",
        skinforce="gallery_switch_thumb",
        focusable="1",
        cursor="hand",
        hoverScale="1.0769",
        trackStates="1",
        thumbColor="@color/fluent_text_secondary",
        thumbCheckedColor="@color/fluent_on_accent",
    )
    update(
        "hotkey",
        skin="fluent_edit",
        colorText="@color/fluent_text",
        padding="8dp,6dp,8dp,6dp",
    )
    update(
        "richedit",
        skin="fluent_edit",
        ncSkin="",
        colorText="@color/fluent_text",
        padding="8dp,6dp,8dp,6dp",
        multiLines="1",
        sbSkin="_skin.sys.scrollbar",
    )
    # SEdit derives from SRichEdit. Keep ordinary edits single-line; local
    # multiLines="1" still opts individual edit controls into multiline mode.
    update("edit", multiLines="0")
    update("spinButton", upSkin="gallery_arrow_up", downSkin="gallery_arrow_down")
    # SCalendar paints its selected accent fill itself before daySkin. An
    # opaque day skin would hide that fill and break on-accent text contrast.
    update(
        "calendar",
        skin="gallery_card",
        colorBkgnd="@color/fluent_card_bg",
        colorText="@color/fluent_text",
        colorSelText="@color/fluent_on_accent",
        colorOtherText="@color/fluent_text_secondary",
        colorSelBg="@color/fluent_accent",
        colorHoverText="@color/fluent_accent",
        prevSkin="gallery_arrow_prev",
        nextSkin="gallery_arrow_next",
        daySkin="",
        weekSkin="",
    )
    update(
        "dateTimePicker",
        skin="fluent_edit",
        ncSkin="",
        btnSkin="gallery_arrow_down",
        colorText="@color/fluent_text",
        cueColor="@color/fluent_text_secondary",
        padding="8dp,0,8dp,0",
    )
    update("header", itemSkin="_skin.sys.header", sortSkin="gallery_sort", **text)
    # The themed item skin overlays row colors; its neutral selected fill
    # requires regular text, not fluent_on_accent.
    update(
        "listctrl",
        skin="gallery_card",
        colorBkgnd="@color/fluent_card_bg",
        colorText="@color/fluent_text",
        colorSelText="@color/fluent_text",
        colorItemBkgnd="@color/fluent_card_bg",
        colorItemBkgnd2="@color/gallery_subtle",
        colorItemHotBkgnd="@color/fluent_fill_hover",
        colorItemSelBkgnd="@color/fluent_fill_pressed",
        itemSkin="_skin.sys.list.item",
        checkSkin="_skin.sys.checkbox",
        sbSkin="_skin.sys.scrollbar",
    )
    # Virtual views take item visuals from their local <template>, not from
    # listctrl/listbox attributes such as itemSkin or colorItemSelBkgnd.
    for tag in ("listview", "mclistview", "tileview"):
        update(
            tag,
            colorText="@color/fluent_text",
            colorBkgnd="@color/fluent_card_bg",
            sbSkin="_skin.sys.scrollbar",
        )
    update("scrollbar", skin="_skin.sys.scrollbar")
    update(
        "group",
        colorText="@color/fluent_text",
        colorLine1="@color/gallery_stroke",
        colorLine2="@color/gallery_stroke",
        round="4dp",
    )
    # SSplitWnd::OnPaint uses sepSkin, not skin, for splitter rectangles.
    # The solid 1x16 SVG stretches correctly in both orientations.
    for tag in ("splitwnd", "splitcol", "splitrow"):
        update(tag, sepSkin="gallery_separator", colorBkgnd="@color/fluent_card_bg")
    update("frame", skin="gallery_card", colorText="@color/fluent_text")
    update(
        "stackPage",
        colorBkgnd="@color/fluent_card_bg",
        colorText="@color/fluent_text",
    )
