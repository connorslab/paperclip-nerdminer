"""Expose the checked-out Paperclip revision to upstream display drivers."""
import subprocess

Import("env")

revision = subprocess.run(
    ["git", "describe", "--tags", "--match", "xbt-v*", "--always", "--dirty"],
    cwd=env.subst("$PROJECT_DIR"), capture_output=True, text=True,
)
version = revision.stdout.strip() or "XBT-dev"
env.Append(CPPDEFINES=[("AUTO_VERSION", env.StringifyMacro(version))])
