import argparse
from typing import Any

from qdcg.utils.errors import NotInitializedError, ValidationError
from qdcg.utils.paths import get_manifest_path, validate_repo_path


def register(subparsers: Any) -> None:
    parser = subparsers.add_parser(
        "query",
        help="Query the code dependency graph",
    )
    parser.add_argument(
        "expression",
        help="Query expression to run",
    )
    parser.add_argument(
        "--repo",
        default=".",
        help="Path to the repository (default: current directory)",
    )
    parser.set_defaults(func=run)


def run(args: argparse.Namespace) -> int:
    expression = args.expression.strip()
    if not expression:
        raise ValidationError("Query expression cannot be empty.")

    repo = validate_repo_path(args.repo)
    manifest_path = get_manifest_path(repo)
    if not manifest_path.is_file():
        raise NotInitializedError(
            f"No index found in {repo}. Run 'qdcg index {repo}' first."
        )

    print(
        f"Validated query '{expression}' for {repo} "
        "(worker integration pending in Stage 5)"
    )
    return 0
