"""Shared helpers that build and run the C++ host tests.

Both ``tools/test.py`` and ``tools/test_shelly.py`` use these helpers,
so the compiler flags are written in exactly one place.
"""

from __future__ import annotations

import pathlib
import subprocess
from collections.abc import Sequence
from dataclasses import dataclass

ROOT = pathlib.Path(__file__).resolve().parents[1]

# Strict warnings: any warning stops the build.
COMMON_FLAGS = ("-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic")


@dataclass(frozen=True)
class CppTest:
    """One C++ test program: tests/<name>.cpp plus the code it checks.

    Attributes:
        name: Test name. The test source is ``tests/<name>.cpp``.
        includes: Header folders. A plain word such as ``power_core``
            means ``components/power_core/include``; a value with a
            slash, such as ``tests/mock_sdk``, is used as written.
        sources: Project source files compiled into the test.
        flags: Extra compiler options, for example ``-pthread``.
        libs: Libraries linked after the sources, for example
            ``-l:libcrypto.so.3``.
        timeout: Seconds the test may run, or None for no limit.
    """

    name: str
    includes: tuple[str, ...] = ()
    sources: tuple[str, ...] = ()
    flags: tuple[str, ...] = ()
    libs: tuple[str, ...] = ()
    timeout: float | None = None


@dataclass(frozen=True)
class PythonCheck:
    """One Python check script from the tests folder.

    Attributes:
        script: Path of the script, relative to the repository root.
        pass_cxx: True if the script accepts ``--cxx`` and builds C++.
        timeout: Seconds the script may run, or None for no limit.
    """

    script: str
    pass_cxx: bool = False
    timeout: float | None = None

    @property
    def name(self) -> str:
        """Return the script file name without its folder and suffix."""
        return pathlib.Path(self.script).stem


def include_flag(folder: str) -> str:
    """Turn a short header folder name into a compiler -I option."""
    if "/" in folder:
        return f"-I{folder}"
    return f"-Icomponents/{folder}/include"


def compile_command(
    cxx: str,
    test: CppTest,
    output: pathlib.Path,
    extra_objects: Sequence[str] = (),
) -> list[str]:
    """Return the full compiler command line for one C++ test.

    The order matters to the linker: options and header folders come
    first, then sources and objects, then libraries.
    """
    return [
        cxx,
        *COMMON_FLAGS,
        *test.flags,
        *(include_flag(folder) for folder in test.includes),
        *test.sources,
        f"tests/{test.name}.cpp",
        *extra_objects,
        *test.libs,
        "-o",
        str(output),
    ]


def build_and_run(
    cxx: str,
    test: CppTest,
    work_dir: pathlib.Path,
    extra_objects: Sequence[str] = (),
) -> None:
    """Compile one C++ test into work_dir and run it.

    Raises subprocess.CalledProcessError if the build or the test fails,
    and subprocess.TimeoutExpired if the test runs too long.
    """
    executable = work_dir / test.name
    build_program(cxx, test, executable, extra_objects)
    subprocess.run([str(executable)], check=True, timeout=test.timeout)


def build_program(
    cxx: str,
    test: CppTest,
    output: pathlib.Path,
    extra_objects: Sequence[str] = (),
) -> None:
    """Compile one C++ test or fixture program into ``output``.

    Raises subprocess.CalledProcessError if the compiler fails.
    """
    command = compile_command(cxx, test, output, extra_objects)
    subprocess.run(command, cwd=ROOT, check=True)


def run_python_check(check: PythonCheck, cxx: str) -> None:
    """Run one Python check script from the repository root."""
    command = ["python3", check.script]
    if check.pass_cxx:
        command += ["--cxx", cxx]
    subprocess.run(command, cwd=ROOT, check=True, timeout=check.timeout)
