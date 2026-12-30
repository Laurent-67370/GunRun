#!/usr/bin/env python3
"""The touch layout of the Android app (android/src/local/gunrun/TouchLayout.java, TouchStick.java) on a PC with a JDK: they have no Android in them."""
import subprocess,sys,tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];HERE=Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as d:
    subprocess.run(['javac','-d',d,ROOT/'android/src/local/gunrun/TouchLayout.java',ROOT/'android/src/local/gunrun/TouchStick.java',HERE/'TouchLayoutTest.java'],check=True)
    rc=subprocess.run(['java','-cp',d,'local.gunrun.TouchLayoutTest']).returncode
print('Touch layout test:','PASS' if rc==0 else 'FAIL');sys.exit(rc)
