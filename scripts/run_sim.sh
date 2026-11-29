#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DEFAULT_PUMPKIN_DIR="$ROOT_DIR/tools/PumpkinOS"
if [[ ! -x "$DEFAULT_PUMPKIN_DIR/pumpkin" && -x "/home/aaw/Projects/Balatro/tools/PumpkinOS/pumpkin" ]]; then
  DEFAULT_PUMPKIN_DIR="/home/aaw/Projects/Balatro/tools/PumpkinOS"
fi
PUMPKIN_DIR="${PUMPKIN_DIR:-$DEFAULT_PUMPKIN_DIR}"
PRC_FILE="${PALM_BIBLE_PRC:-$ROOT_DIR/prc/PalmBible_en_xlite.prc}"
VFS_DIR="$ROOT_DIR/build/pumpkin_vfs"
SAMPLE_BIBLE="$ROOT_DIR/build/SampleKJV.pdb"

MODE="${PALM_BIBLE_SIM_MODE:-1}"
LAUNCHER="${PALM_BIBLE_LAUNCHER:-PalmBible+}"
SCALE="${PALM_BIBLE_SIM_SCALE:-2}"
SIM_W="${PALM_BIBLE_SIM_W:-320}"
SIM_H="${PALM_BIBLE_SIM_H:-320}"
SIM_DIA="${PALM_BIBLE_SIM_DIA:-0}"
INSTALL_SAMPLE=1
EXTRA_PDBS=()

while [[ $# -gt 0 ]]; do
  case "$1" in
    --launcher)
      MODE="0"
      LAUNCHER="Launcher"
      shift
      ;;
    --t3|--portrait)
      SIM_W="320"
      SIM_H="480"
      shift
      ;;
    --t3-landscape|--landscape)
      SIM_W="480"
      SIM_H="320"
      shift
      ;;
    --dia)
      SIM_W="320"
      SIM_H="480"
      SIM_DIA="1"
      shift
      ;;
    --scale)
      SCALE="$2"
      shift 2
      ;;
    --scale=*)
      SCALE="${1#*=}"
      shift
      ;;
    --prc)
      PRC_FILE="$2"
      shift 2
      ;;
    --prc=*)
      PRC_FILE="${1#*=}"
      shift
      ;;
    --pdb)
      EXTRA_PDBS+=("$2")
      INSTALL_SAMPLE=0
      shift 2
      ;;
    --pdb=*)
      EXTRA_PDBS+=("${1#*=}")
      INSTALL_SAMPLE=0
      shift
      ;;
    --no-sample-bible)
      INSTALL_SAMPLE=0
      shift
      ;;
    *)
      echo "Usage: $0 [--launcher] [--t3|--t3-landscape|--dia] [--scale N] [--prc FILE] [--pdb FILE]... [--no-sample-bible]"
      exit 1
      ;;
  esac
done

if [[ ! -f "$PRC_FILE" ]]; then
  echo "PRC not found at $PRC_FILE; building first..."
  make -C "$ROOT_DIR" en
fi

if [[ "$INSTALL_SAMPLE" -eq 1 && ! -f "$SAMPLE_BIBLE" ]]; then
  python3 "$ROOT_DIR/scripts/gen_sample_bible.py" "$SAMPLE_BIBLE"
fi

if [[ ! -x "$PUMPKIN_DIR/pumpkin" ]]; then
  echo "Error: PumpkinOS binary not found at $PUMPKIN_DIR/pumpkin" >&2
  exit 1
fi

# Seed an isolated VFS under build/ so shared PumpkinOS state is not modified.
if [[ ! -d "$VFS_DIR/app_storage" ]]; then
  mkdir -p "$VFS_DIR"
  cp -a "$PUMPKIN_DIR/vfs/." "$VFS_DIR/"
  rm -rf "$VFS_DIR"/app_storage/Palmlatro* "$VFS_DIR"/app_storage/PalmMarkdown* "$VFS_DIR"/app_install/*.prc "$VFS_DIR"/app_install/*.pdb "$VFS_DIR"/app_install/*.PDB
fi

rm -rf "$VFS_DIR"/app_storage/PalmBible*
mkdir -p "$VFS_DIR/app_install"
cp "$PRC_FILE" "$VFS_DIR/app_install/$(basename "$PRC_FILE")"

# Install default snapshot database if present.
if [[ -f "$ROOT_DIR/PBLPSnapshot.PDB" ]]; then
  cp "$ROOT_DIR/PBLPSnapshot.PDB" "$VFS_DIR/app_install/PBLPSnapshot.PDB"
fi

if [[ "$INSTALL_SAMPLE" -eq 1 && -f "$SAMPLE_BIBLE" ]]; then
  cp "$SAMPLE_BIBLE" "$VFS_DIR/app_install/$(basename "$SAMPLE_BIBLE")"
fi

for pdb in "${EXTRA_PDBS[@]}"; do
  if [[ -f "$pdb" ]]; then
    cp "$pdb" "$VFS_DIR/app_install/$(basename "$pdb")"
  else
    echo "Warning: PDB not found: $pdb" >&2
  fi
done

mkdir -p "$ROOT_DIR/build"
cd "$PUMPKIN_DIR"
export PATH="./bin:$PATH"
export LD_LIBRARY_PATH="./bin${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export PALM_BIBLE_VFS_DIR="$VFS_DIR/"
export PALM_BIBLE_LAUNCHER="$LAUNCHER"
export PALM_BIBLE_SIM_MODE="$MODE"
export PALM_BIBLE_SIM_SCALE="$SCALE"
export PALM_BIBLE_SIM_W="$SIM_W"
export PALM_BIBLE_SIM_H="$SIM_H"
export PALM_BIBLE_SIM_DIA="$SIM_DIA"

exec ./pumpkin -d 1 -f "$ROOT_DIR/build/pumpkin.log" -s libscriptlua "$ROOT_DIR/scripts/sim.lua"
