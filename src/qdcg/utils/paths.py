from pathlib import Path

from qdcg.utils.errors import InvalidRepoError, NotInitializedError

QDCG_DIR_NAME = ".qdcg"
MANIFEST_FILENAME = "manifest.json"


def validate_repo_path(raw_path: str) -> Path:
    if not raw_path or not raw_path.strip():
        raise InvalidRepoError("Repository path cannot be empty.")

    try:
        repo = Path(raw_path).expanduser().resolve()
    except OSError as exc:
        raise InvalidRepoError(f"Invalid repository path '{raw_path}': {exc}") from exc

    if not repo.exists():
        raise InvalidRepoError(f"Repository path does not exist: {repo}")
    if not repo.is_dir():
        raise InvalidRepoError(f"Repository path is not a directory: {repo}")
    return repo


def get_qdcg_dir(repo: Path) -> Path:
    return repo / QDCG_DIR_NAME


def get_manifest_path(repo: Path) -> Path:
    return get_qdcg_dir(repo) / MANIFEST_FILENAME


def require_qdcg_dir(repo: Path) -> Path:
    qdcg_dir = get_qdcg_dir(repo)
    if not qdcg_dir.is_dir():
        raise NotInitializedError(
            f"QDCG is not initialized in {repo}. "
            f"Run 'qdcg init {repo}' or 'qdcg index {repo}' first."
        )
    return qdcg_dir
