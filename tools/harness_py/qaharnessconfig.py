import sys
from pathlib import Path
from types import MappingProxyType
from typing import Final

HARNESS_ROOT: Final = Path(__file__).resolve().parent
REPO_ROOT: Final = HARNESS_ROOT.parents[1]
QA_ROOT: Final = REPO_ROOT / "qa"
PLANS_ROOT: Final = QA_ROOT / "plans"
QARUNS_ROOT: Final = QA_ROOT / "qa-runs"

# AppMessage values from src/modules/layout_style.h.
THEME_VALUES: Final = MappingProxyType(
  {
    "white": 1,
    "black": 4,
    "celeste": 2,
    "oxford": 8,
    "white-black": 5,
    "white-oxford": 9,
    "celeste-black": 6,
    "celeste-oxford": 10,
  }
)

for path in (HARNESS_ROOT, REPO_ROOT, QA_ROOT):
  if path not in sys.path:
    sys.path.insert(0, str(path))
