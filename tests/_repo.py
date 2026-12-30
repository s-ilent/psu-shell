"""Repository paths for directly executed test harnesses."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
# Shared repository tools are imported by legacy and native host harnesses.
sys.path.insert(0, str(ROOT))
sys.path.append(str(ROOT / 'tools'))
