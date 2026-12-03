import argparse
import json
from pathlib import Path
from typing import Any

from qdcg.commands import add_repo_path_argument
from qdcg.utils.errors import QdcgError
from qdcg.utils.paths import (
    get_manifest_path,
    require_qdcg_dir,
    validate_repo_path,
)


def register(subparsers: Any) -> None:
    parser = subparsers.add_parser(
        "status",
        help="Show index status for a repository",
    )
    add_repo_path_argument(parser)
    parser.set_defaults(func=run)


def _load_manifest(manifest_path: Path) -> dict[str, Any]:
    try:
        raw = manifest_path.read_text(encoding="utf-8")
        data = json.loads(raw)
    except (OSError, json.JSONDecodeError) as exc:
        raise QdcgError(f"Failed to read manifest {manifest_path}: {exc}") from exc

    if not isinstance(data, dict):
        raise QdcgError(f"Invalid manifest format in {manifest_path}")
    return data


def run(args: argparse.Namespace) -> int:
    repo = validate_repo_path(args.path)
    qdcg_dir = require_qdcg_dir(repo)
    manifest_path = get_manifest_path(repo)

    print(f"Repository: {repo}")
    print(f"QDCG directory: {qdcg_dir}")

    if not manifest_path.is_file():
        print("Index status: initialized (no snapshots built yet)")
        return 0

    manifest = _load_manifest(manifest_path)
    snapshots = manifest.get("snapshots", [])
    if not isinstance(snapshots, list):
        raise QdcgError(f"Invalid 'snapshots' field in {manifest_path}")

    latest = snapshots[0] if snapshots else "(none)"
    git_head = manifest.get("git_head") or "(none)"
    merkle_root = manifest.get("merkle_root") or "(none)"
    built_at = manifest.get("built_at") or "(unknown)"

    print("Index status: ready")
    print(f"Latest snapshot: {latest}")
    print(f"Git HEAD: {git_head}")
    print(f"Merkle root: {merkle_root}")
    print(f"Built at: {built_at}")
    print(f"Retained snapshots: {len(snapshots)}")
    return 0
