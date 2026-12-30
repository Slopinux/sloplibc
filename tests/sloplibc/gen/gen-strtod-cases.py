#!/usr/bin/env python3
"""Writes tests/sloplibc/strtod-cases.h (sloplibc-003).

usage: python3 -I tests/sloplibc/gen/gen-strtod-cases.py > tests/sloplibc/strtod-cases.h

The expected results are computed here with exact fractions, not with a C library: the nearest
double and the nearest float, ties to even, and whether errno must be ERANGE. Python's own
float() must give the same double. Only the standard library; the seed is fixed.
"""

import random
import struct
import sys
from fractions import Fraction

random.seed(0x5D0D)
DOUBLE = (53, -1074, 1023)
SINGLE = (24, -149, 127)


def nearest(value, kind):
    """(significand, exponent, range error) of the nearest number; significand None: infinity."""
    bits, lowest, highest = kind
    if value == 0:
        return 0, 0, False

    def rounded(last):
        scaled = value / Fraction(2) ** last
        whole = scaled.numerator // scaled.denominator
        rest = scaled - whole
        if rest > Fraction(1, 2) or (rest == Fraction(1, 2) and whole % 2):
            whole += 1
        return whole, rest != 0

    top = value.numerator.bit_length() - value.denominator.bit_length()
    if Fraction(2) ** top > value:
        top -= 1
    last = top - bits + 1
    whole, _ = rounded(last)
    # Tiny after rounding with an unlimited exponent.
    tiny = whole * Fraction(2) ** last < Fraction(2) ** (lowest + bits - 1)
    last = max(last, lowest)
    whole, inexact = rounded(last)
    if whole * Fraction(2) ** last >= Fraction(2) ** (highest + 1):
        return None, 0, True
    return whole, last, tiny and inexact


def bits_of(value, negative, kind):
    whole, last, erange = nearest(value, kind)
    number = float("inf") if whole is None else float(whole * Fraction(2) ** last)
    number = -number if negative else number
    code = "<d" if kind is DOUBLE else "<f"
    return int.from_bytes(struct.pack(code, number), "little"), erange


def parse(text):
    """The value of a decimal or hexadecimal number without its sign."""
    text = text.lower()
    if text.startswith("0x"):
        digits, _, exponent = text[2:].partition("p")
        whole, _, fraction = digits.partition(".")
        return (Fraction(int((whole + fraction) or "0", 16), 16 ** len(fraction))
                * Fraction(2) ** int(exponent or 0))
    digits, _, exponent = text.partition("e")
    whole, _, fraction = digits.partition(".")
    exponent = max(-6000, min(6000, int(exponent or 0)))
    return Fraction(int(whole + fraction), 10 ** len(fraction)) * Fraction(10) ** exponent


def exact(value):
    """All digits of a fraction whose denominator is a power of 2."""
    places = value.denominator.bit_length() - 1
    digits = str(value.numerator * 5 ** places).rjust(places + 1, "0")
    return digits[:-places] + "." + digits[-places:] if places else digits


def scientific(text):
    whole, _, fraction = text.partition(".")
    digits = (whole + fraction).lstrip("0")
    point = len(whole) - (len(whole + fraction) - len(digits))
    digits = digits.rstrip("0")
    return f"{digits[0]}.{digits[1:] or '0'}e{point - 1}"


def random_number(kind):
    bits, lowest, highest = kind
    return (Fraction(random.getrandbits(bits - 1) | 1 << (bits - 1))
            * Fraction(2) ** random.randint(lowest, highest - bits + 1))


def cases():
    yield from """0 0.0 .0 0. 00000 0e0 0e99999999999999999999 1 1. .5 0.5 5e-1 1e0 1e1 1E+2 1e-2 10 1e22
        1e23 8.5e22 9007199254740993 9007199254740992 9007199254740991 9007199254740995
        9007199254740993.0000000000000000000000000000000000000000001 123456789012345678901234567890
        1.7976931348623157e308 1.7976931348623158e308 1.7976931348623159e308 1.8e308 1e309 1e400
        1e99999999999999999999 2.2250738585072014e-308 2.2250738585072011e-308 2.2250738585072009e-308
        4.9406564584124654e-324 2.4703282292062327e-324 2.4703282292062328e-324 1e-323 1e-400
        1e-99999999999999999999 3.4028234663852886e38 3.4028235677973366e38 3.4028235677973367e38
        3.5e38 1.1754943508222875e-38 1.17549431e-38 1.17549428e-38 1.40129846e-45 7.006492321624085e-46
        7.0064923216240862e-46 7e-46 0x0 0x0p99999 0x1 0x.8 0x8. 0x1.8p1 0XAP-1 0x1p1023 0x1p1024
        0x1.fffffffffffffp1023 0x1.fffffffffffff7p1023 0x1.fffffffffffff8p1023 0x1p-1022 0x1p-1074
        0x1p-1075 0x1.8p-1075 0x1.00000001p-1075 0x0.fffffffffffffp-1022 0x0.fffffffffffff8p-1022
        0x0.fffffffffffff7p-1022 0x1.00000000000008p0 0x1.000000000000080000000000001p0
        0x1.00000000000018p0 0x123456789abcdef0123456789 0x0.0000000000000000000000000000123p100
        0x1.000001p0 0x1.000003p0 0x1.0000010000000000000001p0 0x1p127 0x1p128 0x1.ffffffp127 0x1p-149
        0x1p-150 0x1.8p-150""".split()
    # Leading and trailing zeros that the exponent makes up for.
    yield "0." + "0" * 400 + "1e401"
    yield "1" + "0" * 400 + "e-400"
    yield "0x" + "0" * 100 + "1" + "0" * 100 + "p-400"
    for _ in range(400):
        digits = "".join(random.choice("0123456789") for _ in range(random.randint(1, 25)))
        point = random.randint(0, len(digits))
        yield f"{digits[:point]}.{digits[point:]}e{random.randint(-345, 320)}"
    for _ in range(200):
        yield f"{random.randint(0, 10 ** random.randint(1, 18))}.{random.randint(0, 999999)}"
    for kind in (DOUBLE, SINGLE):
        for _ in range(150):
            yield f"{float(random_number(kind)):.17g}"
            yield f"{float(random_number(kind)):.9g}"
        # Exactly between two numbers, and the smallest step to each side of that.
        smallest = Fraction(2) ** kind[1]
        halves = [(random_number(kind), None) for _ in range(12)]
        halves = [n + (Fraction(2) ** (n.numerator.bit_length() - n.denominator.bit_length()
                                       - kind[0])) for n, _ in halves]
        halves += [smallest / 2, smallest * 3 / 2, smallest * (2 ** 22 + Fraction(1, 2)),
                   smallest * (2 ** (kind[0] - 1) - Fraction(1, 2)),
                   Fraction(2) ** (kind[2] + 1) - Fraction(2) ** (kind[2] - kind[0])]
        for value in halves:
            text = scientific(exact(value))
            digits, exponent = text.split("e")
            yield text
            yield f"{digits}{'0' * 30}1e{exponent}"
            yield f"{digits[:-1]}{int(digits[-1]) - 1}{'9' * 30}e{exponent}" \
                if digits[-1] != "0" else text
    for _ in range(100):
        digits = "".join(random.choice("0123456789abcdef") for _ in range(random.randint(1, 30)))
        point = random.randint(0, len(digits))
        yield f"0x{digits[:point]}.{digits[point:]}p{random.randint(-1200, 1100)}"


def main():
    print("/* Generated by tests/sloplibc/gen/gen-strtod-cases.py: text, the nearest double and\n"
          " * float, and whether each sets errno to ERANGE. */")
    print("static const struct strtod_case strtod_cases[] = {")
    for text in cases():
        negative = random.random() < 0.3
        value = parse(text)
        double, double_range = bits_of(value, negative, DOUBLE)
        single, single_range = bits_of(value, negative, SINGLE)
        text = ("-" if negative else "") + text
        own = float.fromhex(text) if "0x" in text.lower() and double & (1 << 63) - 1 != \
            0x7FF0000000000000 else None if "0x" in text.lower() else float(text)
        if own is not None and struct.pack("<d", own) != double.to_bytes(8, "little"):
            sys.exit(f"Python disagrees: {text}")
        parts = [text[i:i + 80] for i in range(0, len(text), 80)]
        joined = "\n     ".join(f'"{part}"' for part in parts)
        print(f"    {{{joined},\n     0x{double:016x}, 0x{single:08x}, "
              f"{int(double_range)}, {int(single_range)}}},")
    print("};")


if __name__ == "__main__":
    main()
