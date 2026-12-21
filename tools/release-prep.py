#!/usr/bin/env python3
"""Prepare release screenshots and refresh the README and User Interface galleries."""

import argparse
import json
import re
import shutil
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
RUNS = ROOT / "qa/qa-runs"
GALLERY = ROOT / "docs/assets/screenshots"
PLAN = "release-screenshots"
GALLERY_THEMES = {
  "chalk": ("celeste", "celeste"),
  "emery": ("white", "blackonwhite"),
  "flint": ("black", "whiteonblack"),
  "gabbro": ("oxford", "nightinoxford"),
}
ORIENTATION_SUFFIX = {0: "-horizontal", 1: ""}


def capture_run():
  previous = set(RUNS.glob("*/report.json"))
  subprocess.run([ROOT / "aag-build-qa.sh", "--exec", PLAN, "--force"], cwd=ROOT, check=True)
  reports = [
    path for path in set(RUNS.glob("*/report.json")) - previous
    if json.loads(path.read_text())["plan"] == PLAN
  ]
  if len(reports) != 1:
    raise ValueError(f"Expected one new {PLAN} report, found {len(reports)}")
  return reports[0].parent


def prepare_image(magick, platform, source, target):
  if platform in ("chalk", "gabbro"):
    # A geometric mask also works when the face and its outer corners are both black.
    size = 180 if platform == "chalk" else 260
    center = (size - 1) / 2
    options = [
      "(",
      "-size",
      f"{size}x{size}",
      "xc:black",
      "-fill",
      "white",
      "-draw",
      f"circle {center},{center} {center},{size - 0.5}",
      ")",
      "-alpha",
      "off",
      "-compose",
      "CopyOpacity",
      "-composite",
    ]
  elif platform == "flint":
    options = ["-shave", "1x1", "+repage"]
  elif platform == "emery":
    options = ["-modulate", "120,100,100"]
  else:
    shutil.copyfile(source, target)
    return
  subprocess.run([magick, source, *options, target], check=True)


def prepare_run(magick, run_dir):
  report = json.loads((run_dir / "report.json").read_text())
  if report["plan"] != PLAN or report["status"] != "passed":
    raise ValueError(f"Expected a passing {PLAN} report in {run_dir}")

  sources = {}
  selections = {}
  for step in report["step_outputs"]:
    platform = step["emulator"]
    screenshots = step["screenshot_ctx"]
    paths = [Path(path).resolve() for path in screenshots["paths"]]
    expected = screenshots["expected"]
    if step["status"] != "passed" or not (0 < expected == len(paths) == screenshots["captured"]):
      raise ValueError(
        f"Incomplete captures for step {step['step_id']}: expected {expected}, found {len(paths)}"
      )
    for path in paths:
      if path.parent != run_dir / "screenshots" or path.suffix != ".png" or not path.is_file():
        raise ValueError(f"Invalid screenshot path: {path}")
      if path.name in sources:
        raise ValueError(f"Duplicate screenshot: {path}")
      sources[path.name] = (platform, path)
    if platform not in GALLERY_THEMES or step["capability"] != "all":
      continue
    theme, gallery_theme = GALLERY_THEMES[platform]
    if step["step_args"]["display"] == theme:
      suffix = ORIENTATION_SUFFIX[step["step_args"]["orientation"]]
      target = f"at-a-glance-{platform}-{gallery_theme}{suffix}.png"
      if target in selections:
        raise ValueError(f"Duplicate gallery image: {target}")
      selections[target] = paths[-1].name

  totals = report["resolved"]
  if len(sources) != totals["expected_screenshots"] or len(sources
                                                           ) != totals["captured_screenshots"]:
    raise ValueError("Screenshot paths do not match the report totals")
  if len(selections) != len(GALLERY_THEMES) * len(ORIENTATION_SUFFIX):
    raise ValueError("Expected a gallery image for both orientations of each platform")

  for doc in (ROOT / "README.md", ROOT / "docs/UserInterface.md"):
    image_links = re.findall(r'<img\b[^>]*\bsrc="([^"]+)"', doc.read_text())
    links = {(doc.parent / link).resolve() for link in image_links}
    if not all(GALLERY / name in links for name in selections):
      raise ValueError(f"Gallery links in {doc.relative_to(ROOT)} do not match the selected images")

  output = run_dir / "release-ready"
  with TemporaryDirectory(dir=run_dir) as temp_dir:
    working = Path(temp_dir)
    for name, (platform, source) in sources.items():
      prepare_image(magick, platform, source, working / name)
    output.mkdir(exist_ok=True)
    for name in sources:
      (working / name).replace(output / name)
  for name, source in selections.items():
    shutil.copyfile(output / source, GALLERY / name)
  print(f"Prepared {len(sources)} screenshots in {output}")
  print(f"Updated {len(selections)} images linked by README.md and docs/UserInterface.md")


def main():
  parser = argparse.ArgumentParser(description=__doc__)
  parser.add_argument(
    "--run-dir", type=Path, help="Prepare an existing run without launching emulators"
  )
  args = parser.parse_args()
  magick = shutil.which("magick")
  if magick is None:
    parser.error("ImageMagick (magick) is required")
  try:
    prepare_run(magick, args.run_dir.resolve() if args.run_dir else capture_run())
  except (KeyError, OSError, ValueError, subprocess.CalledProcessError) as error:
    parser.exit(1, f"release-prep: {error}\n")


if __name__ == "__main__":
  main()
