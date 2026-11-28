#!/usr/bin/env python3
"""Generate the per-game files the exporter normally produces.

The runtime cannot be compiled as checked in: ObjectFactory, FrameFactory and the
concrete frames are written by the exporter from the .template files once it has
read a game's .ccn/.mfa. Those files are deliberately not committed, so a plain
`cmake && make` of the runtime has nothing to compile against.

This script fills in the templates with a trivial one-frame project so CI can
build the real runtime, including every extension the exporter would emit.
"""
import argparse
import pathlib
import shutil
import sys

EXTENSIONS = [
    # (header, class)
    ("ArrayExtension", "ArrayExtension"),
    ("AssArrayExtension", "AssArrayExtension"),
    ("IniExtension", "IniExtension"),
    ("IniPlusPlusExtension", "IniPlusPlusExtension"),
    ("BackgroundSystemBoxExtension", "BackgroundSystemBoxExtension"),
    ("TextBlitterExtension", "TextBlitterExtension"),
    ("FileExtension", "FileExtension"),
    ("ViewportExtension", "ViewportExtension"),
    ("ZipExtension", "ZipExtension"),
    ("SaveGameExtension", "SaveGameExtension"),
    ("ValueAddExtension", "ValueAddExtension"),
    ("StoreXExtension", "StoreXExtension"),
    ("CypherObjectExtension", "CypherObjectExtension"),
    ("MooClickExtension", "MooClickExtension"),
    ("StringParserExtension", "StringParserExtension"),
    ("WindowControlExtension", "WindowControlExtension"),
    ("DirectShowExtension", "DirectShowExtension"),
]

FRAME_INDEX = 0


def fill(text: str, values: dict) -> str:
    for key, value in values.items():
        text = text.replace("{{ %s }}" % key, str(value))
    return text


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--runtime", required=True, type=pathlib.Path)
    args = parser.parse_args()

    runtime = args.runtime.resolve()
    if not (runtime / "CMakeLists.txt").is_file():
        print(f"not a runtime directory: {runtime}", file=sys.stderr)
        return 1

    include = runtime / "include"
    source = runtime / "source"

    # The exporter flattens each extension folder into the project's include and
    # source directories, so do the same here. That is what makes CI compile the
    # extension objects exactly as an exported game would.
    extension_root = runtime / "extensions"
    for extension_dir in sorted(extension_root.glob("*/")):
        for part in ("include", "source"):
            src_dir = extension_dir / part
            if not src_dir.is_dir():
                continue
            for file in src_dir.rglob("*"):
                if not file.is_file():
                    continue
                relative = file.relative_to(src_dir)
                destination = (include if part == "include" else source) / relative
                destination.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(file, destination)

    # ObjectFactory: no objects, but every extension must be includable so a
    # change that breaks an extension header fails here rather than at export.
    extension_includes = "".join(
        f'#include "{header}.h"\n' for header, _class in EXTENSIONS
    )
    object_factory_h = fill(
        (include / "ObjectFactory.template.h").read_text(),
        {
            "EXTENSION_INCLUDES": extension_includes,
            "OBJECT_INFO_FUNCTIONS_DEFINITIONS": "",
        },
    )
    (include / "ObjectFactory.h").write_text(object_factory_h)

    object_factory_cpp = fill(
        (source / "ObjectFactory.template.cpp").read_text(),
        {"OBJECT_INFO_CASES": "", "OBJECT_INFO_FUNCTIONS": ""},
    )
    (source / "ObjectFactory.cpp").write_text(object_factory_cpp)

    # One empty frame.
    frame_h = fill(
        (include / "Frame.template.h").read_text(),
        {
            "FRAME_INDEX": FRAME_INDEX,
            "EVENT_INCLUDES": "",
            "OBJECT_SELECTORS": "",
            "LOOP_INCLUDES": "",
            "TIMER_EVENT_INCLUDES": "",
            "TRUE_EVENT_INCLUDES": "",
            "RUN_ONCE_CONDITION": "",
            "ONLY_ONE_ACTION_WHEN_LOOP_CONDITION": "",
        },
    )
    (include / f"GeneratedFrame{FRAME_INDEX}.h").write_text(frame_h)

    frame_cpp = fill(
        (source / "Frame.template.cpp").read_text(),
        {
            "FRAME_INDEX": FRAME_INDEX,
            "FRAME_NAME": "Test Frame",
            "FRAME_WIDTH": 640,
            "FRAME_HEIGHT": 480,
            "FRAME_BACKGROUND_COLOR": 0,
            "LAYER_INIT": "",
            "OBJECT_INSTANCES": "",
            "OBJECT_SELECTORS_INIT": "",
            "GROUP_ACTIVE": "",
            "SOUNDS_USED": "",
            "EVENT_TIMER_UPDATE_LOOP": "",
            "EVENT_NORMAL_UPDATE_LOOP": "",
            "EVENT_FUNCTIONS": "",
        },
    )
    (source / f"Frame{FRAME_INDEX}.cpp").write_text(frame_cpp)

    frame_factory = fill(
        (source / "FrameFactory.template.cpp").read_text(),
        {
            "FRAME_INCLUDES": f'#include "GeneratedFrame{FRAME_INDEX}.h"\n',
            "FRAME_CASES": (
                f"        case {FRAME_INDEX}:\n"
                f"            return std::make_unique<GeneratedFrame{FRAME_INDEX}>();"
            ),
            "FRAME_COUNT": 1,
        },
    )
    (source / "FrameFactory.cpp").write_text(frame_factory)


    # EffectBank is generated from the game's shaders; the runtime needs the class
    # to exist even when a project has none.
    effect_bank_h = fill(
        (include / "EffectBank.template.h").read_text(),
        {"EFFECT_DEFINITIONS": ""},
    )
    (include / "EffectBank.h").write_text(effect_bank_h)

    (source / "EffectBank.cpp").write_text(
        fill((source / "EffectBank.template.cpp").read_text(), {"EFFECT_FUNCTIONS": ""})
    )

    # Banks are generated with the game's assets.
    for name, key in (
        ("FontBank", "FONTS"),
        ("ImageBank", "IMAGES"),
        ("SoundBank", "SOUNDS"),
    ):
        (source / f"{name}.cpp").write_text(
            fill((source / f"{name}.template.cpp").read_text(), {key: ""})
        )

    # Application settings come from the project's properties.
    (source / "AppData.cpp").write_text(
        fill(
            (source / "AppData.template.cpp").read_text(),
            {
                "app_name": "NuclearRT Test",
                "about_box": "",
                "window_width": 640,
                "window_height": 480,
                "target_fps": 60,
                "border_color": 0,
                "fullscreen_on_start": "false",
                "fit_inside": "true",
                "resize_display": "true",
                "dont_center_frame": "false",
                "anti_aliasing_when_resizing": "false",
                "sample_over_frame": "false",
                "multi_samples": 0,
                "sample_unfocused": "false",
                "global_values": "{}",
                "global_strings": "{}",
                "control_types": "{}",
                "control_keys": "{}",
                "player_scores": "{}",
                "player_lives": "{}",
            },
        )
    )

    generated = [
        "include/ObjectFactory.h",
        "source/ObjectFactory.cpp",
        f"include/GeneratedFrame{FRAME_INDEX}.h",
        f"source/Frame{FRAME_INDEX}.cpp",
        "source/FrameFactory.cpp",
        "include/EffectBank.h",
        "source/EffectBank.cpp",
        "source/FontBank.cpp",
        "source/ImageBank.cpp",
        "source/SoundBank.cpp",
        "source/AppData.cpp",
    ]
    print("generated: " + ", ".join(generated))
    return 0


if __name__ == "__main__":
    sys.exit(main())
