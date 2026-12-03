#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import re
import struct
import sys
import math
from decimal import Decimal

def hex_to_signed(hexstr: str, bits: int) -> int:
    """Convert hex string to signed integer of given bit width."""
    iv = int(hexstr, 16)
    if iv >= 1 << (bits - 1):
        iv -= 1 << bits
    return iv


def hex_to_float32(hexstr: str) -> float:
    """Convert 8-digit hex as IEEE-754 float32 bit pattern."""
    iv = int(hexstr, 16)
    packed = iv.to_bytes(4, byteorder='big')
    return struct.unpack('>f', packed)[0]


def hex_to_float64(hexstr: str) -> float:
    """Convert 16-digit hex as IEEE-754 float64 bit pattern."""
    iv = int(hexstr, 16)
    packed = iv.to_bytes(8, byteorder='big')
    return struct.unpack('>d', packed)[0]


def round_to_float32(val: float) -> float:
    """Round a Python float to the binary32 value consumed by the assembler."""
    return struct.unpack('>f', struct.pack('>f', val))[0]


def format_float(val: float, significant_digits: int) -> str:
    """Emit a no-exponent decimal that preserves the requested FP value."""
    if not math.isfinite(val):
        raise ValueError("portable DOT does not support NaN or infinity")
    raw = format(val, f'.{significant_digits}g')
    if 'e' in raw.lower():
        raw = format(Decimal(raw), 'f')
    if '.' not in raw:
        raw += '.0'
    return raw


def repl(match: re.Match) -> str:
    type_str = match.group('type')
    num = match.group('num') or match.group('num_only')

    # Explicit typed operands
    if type_str:
        # Integer types
        if type_str.startswith('i'):
            bits = int(type_str[1:])
            if num.lower().startswith('0x'):
                val = hex_to_signed(num[2:], bits)
            else:
                val = int(num)
            return f"{type_str} {val}"
        # Floating types
        if type_str == 'float':
            if num.lower().startswith('0x'):
                hex_digits = num[2:]
                if len(hex_digits) == 16:
                    # LLVM prints an exact float constant through its
                    # 64-bit hexadecimal floating-point representation.
                    val = round_to_float32(hex_to_float64(hex_digits))
                elif len(hex_digits) == 8:
                    # Keep compatibility with the legacy raw-binary32 form.
                    val = hex_to_float32(hex_digits)
                else:
                    raise ValueError(
                        f"unsupported hexadecimal float literal: {num}")
            else:
                val = round_to_float32(float(num))
            return f"{type_str} {format_float(val, 9)}"
        if type_str == 'double':
            if num.lower().startswith('0x') and len(num) - 2 == 16:
                val = hex_to_float64(num[2:])
            elif num.lower().startswith('0x'):
                raise ValueError(
                    f"unsupported hexadecimal double literal: {num}")
            else:
                val = float(num)
            return f"{type_str} {format_float(val, 17)}"

    # Fallback: standalone literals (e.g., after fadd double ... )
    if num.lower().startswith('0x'):
        hex_digits = num[2:]
        # IEEE float/double patterns
        if len(hex_digits) == 16:
            val = hex_to_float64(hex_digits)
            return format_float(val, 17)
        if len(hex_digits) == 8:
            val = hex_to_float32(hex_digits)
            return format_float(val, 9)
        # Other lengths: integer
        return str(int(num, 16))
    # Scientific notation fallback
    val = float(num)
    return format_float(val, 17)


def convert_file(infile: str, outfile: str):
    # Match typed operands or standalone literals
    pattern = re.compile(
        r"\b(?P<type>i1|i8|i16|i32|i64|float|double)\s+"
        r"(?P<num>0x[0-9A-Fa-f]+|[+-]?\d+\.\d+[eE][+-]?\d+)\b"
        r"|(?P<num_only>0x[0-9A-Fa-f]+|[+-]?\d+\.\d+[eE][+-]?\d+)\b"
    )

    with open(infile, 'r', encoding='utf-8') as f:
        text = f.read()
    new_text = pattern.sub(repl, text)
    with open(outfile, 'w', encoding='utf-8') as f:
        f.write(new_text)

if __name__ == '__main__':
    if len(sys.argv) != 3:
        print(f"Usage: {sys.argv[0]} <input_file> <output_file>")
        sys.exit(1)
    convert_file(sys.argv[1], sys.argv[2])
    print("Conversion complete.")
