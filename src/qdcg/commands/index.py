import argparse
from typing import Any

from qdcg.commands import add_repo_path_argument
from qdcg.utils.paths import get_manifest_path, validate_repo_path


def register(subparsers: Any) -> None:
    parser = subparsers.add_parser(
        "index",
        help="Index a repository",
    )
    add_repo_path_argument(parser)
    parser.add_argument(
        "--full",
        action="store_true",
        help="Rebuild the full graph instead of incremental update",
    )
    parser.add_argument(
        "-v",
        "--verbose",
        action="store_true",
        help="Show detailed indexing output",
    )
    parser.set_defaults(func=run)


def run(args: argparse.Namespace) -> int:
    repo = validate_repo_path(args.path)
    has_manifest = get_manifest_path(repo).is_file()
    mode = "full" if args.full or not has_manifest else "incremental"

    print(
        f"Validated {mode} index target: {repo} "
        "(C++ indexer integration pending in Stage 4)"
    )
    return 0
