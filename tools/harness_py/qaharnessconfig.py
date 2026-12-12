import sys
from pathlib import Path
from types import MappingProxyType
from typing import Final

HARNESS_ROOT: Final = Path(__file__).resolve().parent
REPO_ROOT: Final = HARNESS_ROOT.parents[1]
QA_ROOT: Final = REPO_ROOT / "qa"
PLANS_ROOT: Final = QA_ROOT / "plans"
QARUNS_ROOT: Final = QA_ROOT / "qa-runs"

THEME_VALUES: Final = MappingProxyType(
  {
    "white": 1,
    "black": 2,
    "celeste": 3,
    "oxford": 4,
    "white-black": 12,
    "white-oxford": 14,
    "celeste-black": 32,
    "celeste-oxford": 34,
  }
)

for path in (HARNESS_ROOT, REPO_ROOT, QA_ROOT):
  if path not in sys.path:
    sys.path.insert(0, str(path))
