# SPDX-License-Identifier: Apache-2.0
class FormatError(ValueError):
    """Raised when wire-format invariants are violated."""

class TruncatedDataError(FormatError):
    """Raised when a declared packet or segment extends beyond available bytes."""
