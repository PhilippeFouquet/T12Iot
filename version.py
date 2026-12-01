import inspect
import os
import subprocess

Import("env")

lib_dir = os.path.dirname(os.path.abspath(inspect.getfile(inspect.currentframe())))
try:
    tag = subprocess.check_output(
        ["git", "describe", "--tags", "--always"],
        cwd=lib_dir,
        stderr=subprocess.DEVNULL
    ).decode().strip().lstrip("v")
except Exception:
    tag = "0.0.0-dev"

env.Append(CPPDEFINES=[("T12IOT_VERSION", f'\\"{tag}\\"')])
print(f"[T12Iot] Library version from Git tag: {tag}")
