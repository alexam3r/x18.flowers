"""PlatformIO post-script for the [env:esp32-c3-ota] environment.

Reads OTA credentials (OTA_PASS, falling back to MQTT_PASS) and an optional
OTA_HOST IP/hostname from the git-ignored include/Secrets.h so secrets and
local IPs never have to be placed in platformio.ini.
"""

import os
import re
import shlex

Import("env")  # noqa: F821  # Provided by PlatformIO SCons runtime

DEFAULT_OTA_PORT = "ESP-Flowers.local"


def _strip_c_comments(text: str) -> str:
    """Remove // and /* ... */ comments without stripping string literals."""
    pattern = re.compile(
        r'"(?:\\.|[^"\\])*"|//[^\n]*|/\*.*?\*/',
        re.DOTALL,
    )

    def _replacer(match: re.Match) -> str:
        token = match.group(0)
        return token if token.startswith('"') else ""

    return pattern.sub(_replacer, text)


def _read_secret_defines(secrets_path: str) -> dict:
    if not os.path.isfile(secrets_path):
        return {}
    with open(secrets_path, "r", encoding="utf-8") as fh:
        cleaned = _strip_c_comments(fh.read())

    defines = {}
    for match in re.finditer(
        r'^\s*#define\s+([A-Z0-9_]+)\s+"((?:\\.|[^"\\])*)"',
        cleaned,
        re.MULTILINE,
    ):
        key = match.group(1)
        # Unescape \" and \\ inside C string literals.
        val = match.group(2).replace(r'\"', '"').replace(r"\\", "\\")
        defines[key] = val
    return defines


def _configure_ota() -> None:
    project_dir = env.subst("$PROJECT_DIR")  # noqa: F821
    secrets_path = os.path.join(project_dir, "include", "Secrets.h")
    defines = _read_secret_defines(secrets_path)
    if not defines:
        return

    # Optional OTA_HOST override from include/Secrets.h, applied only when
    # upload_port was not customized in platformio.ini or via --upload-port.
    current_port = env.subst("$UPLOAD_PORT").strip()  # noqa: F821
    ota_host = defines.get("OTA_HOST", "").strip()
    if ota_host and (not current_port or current_port == DEFAULT_OTA_PORT):
        env.Replace(UPLOAD_PORT=ota_host)  # noqa: F821
        current_port = ota_host

    # Automatically supply --auth=<OTA_PASS or MQTT_PASS> unless already given.
    existing_flags = [
        str(f) for f in (env.get("UPLOADERFLAGS", []) + env.get("UPLOAD_FLAGS", []))  # noqa: F821
    ]
    has_auth = any(
        f == "-a" or f.startswith("--auth") for f in existing_flags
    )

    ota_pass = defines.get("OTA_PASS") or defines.get("MQTT_PASS")
    if ota_pass and not has_auth:
        # Escape literal '$' for SCons variable expansion in $UPLOADCMD.
        auth_arg = shlex.quote(f"--auth={ota_pass}").replace("$", "$$")
        env.Append(UPLOADERFLAGS=[auth_arg])  # noqa: F821
        print(
            f"[OTA] Target: {current_port or DEFAULT_OTA_PORT} "
            "(auth loaded from include/Secrets.h)"
        )
    else:
        print(f"[OTA] Target: {current_port or DEFAULT_OTA_PORT}")


_configure_ota()
