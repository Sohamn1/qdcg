class QdcgError(Exception):
    def __init__(self, message: str, exit_code: int = 1) -> None:
        super().__init__(message)
        self.exit_code = exit_code


class InvalidRepoError(QdcgError):
    pass


class NotInitializedError(QdcgError):
    pass


class ValidationError(QdcgError):
    def __init__(self, message: str) -> None:
        super().__init__(message, exit_code=2)
