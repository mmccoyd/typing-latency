"""Minimal local stub for pyarrow — surface used by typing_latency only."""

# SPDX-FileCopyrightText: 2026 Michael McCoyd
# SPDX-License-Identifier: MIT

from collections.abc import Mapping, Sequence
from typing import Any, Generic, Self, TypeVar, overload

from . import compute as compute

# --- Type-system primitives -------------------------------------------------

class DataType:
    """Opaque pyarrow data-type marker."""

class Schema:
    """Opaque pyarrow schema."""

class Scalar:
    """Base for pyarrow scalars."""

class FloatScalar(Scalar):
    """Scalar of a floating-point pyarrow array."""

_S = TypeVar('_S', bound=Scalar)

# --- Arrays -----------------------------------------------------------------

class Array(Generic[_S]):
    def __len__(self) -> int: ...
    def to_pylist(self) -> list[Any]: ...

class ChunkedArray:
    def combine_chunks(self) -> Array[Any]: ...
    def __len__(self) -> int: ...

# --- Record batches and tables ---------------------------------------------

class RecordBatch:
    @classmethod
    def from_arrays(
        cls,
        arrays: Sequence[Array[Any]],
        names: Sequence[str],
    ) -> Self: ...

class Table:
    @classmethod
    def from_batches(cls, batches: Sequence[RecordBatch]) -> Self: ...

    # source uses two call shapes: names=... or schema=...
    @overload
    @classmethod
    def from_arrays(
        cls,
        arrays: Sequence[Array[Any]],
        names: Sequence[str],
    ) -> Self: ...
    @overload
    @classmethod
    def from_arrays(
        cls,
        arrays: Sequence[Array[Any]],
        *,
        schema: Schema,
    ) -> Self: ...

    def select(self, columns: Sequence[str]) -> Self: ...
    def to_pydict(self) -> dict[str, list[Any]]: ...
    def __getitem__(self, key: str) -> ChunkedArray: ...
    def __len__(self) -> int: ...

# --- Free functions ---------------------------------------------------------

def array(
    obj: object,
    type: DataType | None = None,
    *,
    from_pandas: bool = False,
) -> Array[Any]: ...

def table(
    data: Mapping[str, Sequence[Any] | Array[Any]],
) -> Table: ...

def concat_arrays(arrays: Sequence[Array[Any]]) -> Array[Any]: ...

def schema(fields: Sequence[tuple[str, DataType]]) -> Schema: ...

# --- Type factories ---------------------------------------------------------

def int16() -> DataType: ...
def uint16() -> DataType: ...
def uint32() -> DataType: ...
def float32() -> DataType: ...
def float64() -> DataType: ...
def string() -> DataType: ...
