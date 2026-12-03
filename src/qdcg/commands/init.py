import argparse
from typing import Any

from qdcg.commands import add_repo_path_argument
from qdcg.utils.errors import QdcgError
from qdcg.utils.paths import get_qdcg_dir, validate_repo_path


def register(subparsers: Any) -> None:
    parser = subparsers.add_parser(
        "init",
        help="Initialize QDCG in a repository",
    )
    add_repo_path_argument(parser)
    parser.set_defaults(func=run)


def run(args: argparse.Namespace) -> int:
    repo = validate_repo_path(args.path)
    qdcg_dir = get_qdcg_dir(repo)

    if qdcg_dir.exists() and not qdcg_dir.is_dir():
        raise QdcgError(
            f"Cannot initialize: {qdcg_dir} exists and is not a directory."
        )

    if qdcg_dir.is_dir():
        print(f"QDCG is already initialized in {repo}")
        return 0

    try:
        qdcg_dir.mkdir(exist_ok=True)
    except OSError as exc:
        raise QdcgError(f"Failed to create {qdcg_dir}: {exc}") from exc

    print(f"Initialized QDCG in {qdcg_dir}")
    return 0
