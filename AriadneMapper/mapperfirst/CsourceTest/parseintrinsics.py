#!/usr/bin/env python3
"""
This script reads an LLVM IR file, transforms all calls to llvm.fmuladd.f64 and llvm.fmuladd.f32
into separate fmul and fadd instructions, and removes any 'optnone' attributes from the file.

Example IR before:
  %112 = call double @llvm.fmuladd.f64(double %100, double %103, double %111)
  %38 = call double @llvm.fmuladd.f64(double %35, double %37, double 0x400DA35A426BB55B)
  %99 = call float  @llvm.fmuladd.f32(float 1.0, float %x, float 2.0)
; Function Attrs: noinline nounwind optnone uwtable

After transform:
  %t112 = fmul double %100, %103
  %112  = fadd double %t112, %111
  %t38  = fmul double %35, %37
  %38   = fadd double %t38, 0x400DA35A426BB55B
  %t99  = fmul float 1.0, %x
  %99   = fadd float %t99, 2.0
; Function Attrs: noinline nounwind uwtable

Usage:
  python3 fmuladd_split.py input.ll -o output.ll
"""

import re
import argparse

# Extended regex to support both SSA (%var) and constants (decimal, hex, scientific)
fmuladd_pattern = re.compile(
    r"^(?P<indent>\s*)(?P<dest>%[\w\.]+)\s*=\s*call\s+(?P<ty>double|float)\s+@llvm\.fmuladd\.f(?:64|32)"
    r"\(\s*(?P=ty)\s+(?P<a>%[\w\.]+|[-+]?(?:0x[\da-fA-F]+|\d+\.?\d*(?:[eE][-+]?\d+)?))\s*,"
    r"\s*(?P=ty)\s+(?P<b>%[\w\.]+|[-+]?(?:0x[\da-fA-F]+|\d+\.?\d*(?:[eE][-+]?\d+)?))\s*,"
    r"\s*(?P=ty)\s+(?P<c>%[\w\.]+|[-+]?(?:0x[\da-fA-F]+|\d+\.?\d*(?:[eE][-+]?\d+)?))\s*\)"
    r"(?P<rest>.*)$",
    re.MULTILINE
)

def fmuladd_repl(match):
    indent = match.group('indent')
    dest = match.group('dest')
    ty = match.group('ty')
    a = match.group('a')
    b = match.group('b')
    c = match.group('c')
    rest = match.group('rest')
    # temp var based on dest numbered name
    dest_num = dest.lstrip('%')
    tvar = f"%t{dest_num}"
    inst1 = f"{indent}{tvar} = fmul {ty} {a}, {b}\n"
    inst2 = f"{indent}{dest} = fadd {ty} {tvar}, {c}{rest}\n"
    return inst1 + inst2

def transform_content(content: str) -> str:
    # 1) Replace all fmuladd calls
    content = fmuladd_pattern.sub(fmuladd_repl, content)
    # 2) Remove 'optnone' attributes
    content = re.sub(r"\s*optnone\b", "", content)
    return content

def transform_file(in_path: str, out_path: str = None):
    with open(in_path, 'r') as fin:
        content = fin.read()

    new_content = transform_content(content)

    if out_path:
        with open(out_path, 'w') as fout:
            fout.write(new_content)
    else:
        print(new_content)

def main():
    parser = argparse.ArgumentParser(
        description='Split llvm.fmuladd calls into fmul + fadd and remove optnone attributes'
    )
    parser.add_argument('input', help='Path to the input LLVM IR file')
    parser.add_argument('-o', '--output', help='Path to the output file (default: stdout)')
    args = parser.parse_args()

    transform_file(args.input, args.output)

if __name__ == '__main__':
    main()
