"""Copy unchanged UE 5.8 template packages while Unreal Editor is closed.

Run with UE's bundled Python. No Unreal module or third-party dependency is used.
This stages a fixed candidate dependency set; it does not validate UObject loads.
Copyright of the copied Epic Games template content is retained unchanged.
"""

import argparse
import csv
import hashlib
import io
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile


TEMPLATE = Path("Templates/TemplateResources/High/Characters/Content/Mannequins")
DESTINATION = Path("Content/Characters/Mannequins")
MANIFEST = Path("docs/references/metroidvania/manny/template-assets.json")
ROOT_ASSETS = (
    "Meshes/SKM_Manny_Simple",
    "Meshes/SK_Mannequin",
    "Anims/Unarmed/MM_Idle",
    "Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd",
    "Anims/Unarmed/Jump/MM_Jump",
    "Anims/Unarmed/Jump/MM_Fall_Loop",
    "Anims/Unarmed/Jump/MM_Land",
    "Anims/Unarmed/Jump/MM_Dash",
)
# Fixed from the template's package-reference candidates. Editor AssetRegistry
# and actual loads must verify dependencies separately; this is not a parser.
ASSETS = tuple(sorted(set(ROOT_ASSETS) | {
    "Materials/M_Mannequin",
    "Materials/Manny/MI_Manny_01_New",
    "Materials/Manny/MI_Manny_02_New",
    "Materials/Quinn/MI_Quinn_01",
    "Materials/Quinn/MI_Quinn_02",
    "Meshes/SKM_Quinn_Simple",
    "Rigs/CR_Mannequin_Body",
    "Rigs/PA_Mannequin",
    "Textures/Manny/T_Manny_01_BN",
    "Textures/Manny/T_Manny_01_D",
    "Textures/Manny/T_Manny_01_MRA",
    "Textures/Manny/T_Manny_02_BN",
    "Textures/Manny/T_Manny_02_D",
    "Textures/Manny/T_Manny_02_MRA",
    "Textures/Quinn/T_Quinn_01_D",
    "Textures/Quinn/T_Quinn_01_MRA",
    "Textures/Quinn/T_Quinn_01_N",
    "Textures/Quinn/T_Quinn_02_D",
    "Textures/Quinn/T_Quinn_02_MRA",
    "Textures/Quinn/T_Quinn_02_N",
    "Textures/Shared/T_UE_Logo_M",
}))


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def require_editor_closed():
    if os.name != "nt":
        raise RuntimeError("This staging command requires Windows process checks.")
    result = subprocess.run(["tasklist", "/FO", "CSV", "/NH"], check=True,
                            capture_output=True, text=True, errors="replace")
    running = [row[0] for row in csv.reader(io.StringIO(result.stdout))
               if row and row[0].lower() in ("unrealeditor.exe", "unrealeditor-cmd.exe")]
    if running:
        raise RuntimeError("Close Unreal Editor before staging: " + ", ".join(running))


def plan_files(pairs):
    """Preflight every target before copying any package; never overwrite."""
    plan = []
    for source, target in pairs:
        if not source.is_file():
            raise RuntimeError("Missing template package: " + str(source))
        digest = sha256(source)
        exists = target.exists()
        if exists and (not target.is_file() or sha256(target) != digest):
            raise RuntimeError("Refusing to overwrite different content: " + str(target))
        plan.append((source, target, digest, source.stat().st_size, not exists))
    return plan


def copy_missing(plan):
    copied = 0
    for source, target, digest, _size, missing in plan:
        if not missing:
            continue
        target.parent.mkdir(parents=True, exist_ok=True)
        with source.open("rb") as original, target.open("xb") as output:
            shutil.copyfileobj(original, output)
        if sha256(target) != digest:
            raise RuntimeError("Copied package hash mismatch: " + str(target))
        copied += 1
    return copied


def self_test():
    with tempfile.TemporaryDirectory(prefix="manny-stage-") as directory:
        root = Path(directory)
        source, source2 = root / "source", root / "source2"
        target, target2 = root / "target", root / "target2"
        source.write_bytes(b"original Epic package")
        source2.write_bytes(b"second package")
        pairs = [(source, target), (source2, target2)]
        assert copy_missing(plan_files(pairs)) == 2
        assert copy_missing(plan_files(pairs)) == 0
        target.unlink()
        target2.write_bytes(b"existing user content")
        try:
            copy_missing(plan_files(pairs))
        except RuntimeError as error:
            assert "Refusing to overwrite" in str(error)
        else:
            raise AssertionError("Conflicting content was not refused")
        assert not target.exists(), "A package was copied before preflight completed"
        assert target2.read_bytes() == b"existing user content"
    print("PASS: identical rerun; conflict refused before any copy; content preserved")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--engine-root", type=Path, default=Path("E:/Unreal engine/UE_5.8"))
    parser.add_argument("--check", action="store_true", help="Verify hashes and manifest without writing")
    parser.add_argument("--self-test", action="store_true", help="Exercise copy and conflict safeguards in a temporary folder")
    args = parser.parse_args()
    if args.self_test:
        self_test()
        return
    require_editor_closed()
    project = Path(__file__).resolve().parents[1]
    engine = args.engine_root.resolve()
    version = json.loads((engine / "Engine/Build/Build.version").read_text(encoding="utf-8"))
    if (version["MajorVersion"], version["MinorVersion"]) != (5, 8):
        raise RuntimeError("Only the project's UE 5.8 template packages are supported")
    plan = plan_files([(engine / TEMPLATE / (name + ".uasset"),
                        project / DESTINATION / (name + ".uasset")) for name in ASSETS])
    manifest = {
        "schema_version": 1,
        "source": "Installed Unreal Engine High Characters template resources",
        "engine_version": version,
        "source_root_relative_path": TEMPLATE.as_posix(),
        "destination_root_relative_path": DESTINATION.as_posix(),
        "package_root": "/Game/Characters/Mannequins",
        "copyright_notice": "Copyright Epic Games, Inc. All Rights Reserved.",
        "copyright_notice_source": "Templates/TP_ThirdPerson/Source/TP_ThirdPerson/TP_ThirdPersonCharacter.h:1",
        "rights_note": "Original Epic Games template content and applicable Unreal Engine terms are retained; no relicensing is implied.",
        "copy_method": "Byte-for-byte copies; no package editing, renaming or redirector changes",
        "dependency_selection": "Fixed candidate set from template package-reference strings; AssetRegistry and UObject load validation are recorded separately",
        "root_assets": ["/Game/Characters/Mannequins/" + name for name in ROOT_ASSETS],
        "asset_count": len(plan),
        "total_bytes": sum(item[3] for item in plan),
        "assets": [{"source_relative_path": source.relative_to(engine).as_posix(),
                    "destination_relative_path": target.relative_to(project).as_posix(),
                    "sha256": digest, "bytes": size}
                   for source, target, digest, size, _missing in plan],
    }
    serialized = json.dumps(manifest, ensure_ascii=False, indent=2) + "\n"
    manifest_path = project / MANIFEST
    missing_count = sum(item[4] for item in plan)
    if args.check:
        if missing_count:
            raise RuntimeError(f"{missing_count} template packages have not been staged")
        if not manifest_path.is_file() or manifest_path.read_text(encoding="utf-8") != serialized:
            raise RuntimeError("Template provenance manifest is missing or differs")
        print(f"PASS: {len(plan)} unchanged packages, {manifest['total_bytes']} bytes, manifest matches")
        return
    copied = copy_missing(plan)
    manifest_path.parent.mkdir(parents=True, exist_ok=True)
    if not manifest_path.exists() or manifest_path.read_text(encoding="utf-8") != serialized:
        manifest_path.write_text(serialized, encoding="utf-8", newline="\n")
    print(f"Staged {copied}; reused {len(plan) - copied}; total {len(plan)} packages, {manifest['total_bytes']} bytes")
    print("Pending: Unreal AssetRegistry registration, native loads and visual acceptance")


if __name__ == "__main__":
    main()
