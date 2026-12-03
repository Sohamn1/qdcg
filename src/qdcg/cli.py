import argparse
from collections.abc import Sequence
import sys

from qdcg.commands import index, init, query, status
from qdcg.utils.errors import QdcgError


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="qdcg",
        description="Queryable Code Dependency Graph",
    )

    subparsers = parser.add_subparsers(
        dest="command",
        required=True,
    )

    for command in (init, index, status, query):
        command.register(subparsers)

    return parser


def main(argv: Sequence[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        return args.func(args)
    except QdcgError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return exc.exit_code


if __name__ == "__main__":
    raise SystemExit(main())
