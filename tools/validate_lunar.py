"""Validate the 1900-2100 lunar table + conversion against known festival dates."""
import datetime

LUNAR_INFO = [
    0x04bd8, 0x04ae0, 0x0a570, 0x054d5, 0x0d260, 0x0d950, 0x16554, 0x056a0, 0x09ad0, 0x055d2,  # 1900-1909
    0x04ae0, 0x0a5b6, 0x0a4d0, 0x0d250, 0x1d255, 0x0b540, 0x0d6a0, 0x0ada2, 0x095b0, 0x14977,  # 1910-1919
    0x04970, 0x0a4b0, 0x0b4b5, 0x06a50, 0x06d40, 0x1ab54, 0x02b60, 0x09570, 0x052f2, 0x04970,  # 1920-1929
    0x06566, 0x0d4a0, 0x0ea50, 0x06e95, 0x05ad0, 0x02b60, 0x186e3, 0x092e0, 0x1c8d7, 0x0c950,  # 1930-1939
    0x0d4a0, 0x1d8a6, 0x0b550, 0x056a0, 0x1a5b4, 0x025d0, 0x092d0, 0x0d2b2, 0x0a950, 0x0b557,  # 1940-1949
    0x06ca0, 0x0b550, 0x15355, 0x04da0, 0x0a5b0, 0x14573, 0x052b0, 0x0a9a8, 0x0e950, 0x06aa0,  # 1950-1959
    0x0aea6, 0x0ab50, 0x04b60, 0x0aae4, 0x0a570, 0x05260, 0x0f263, 0x0d950, 0x05b57, 0x056a0,  # 1960-1969
    0x096d0, 0x04dd5, 0x04ad0, 0x0a4d0, 0x0d4d4, 0x0d250, 0x0d558, 0x0b540, 0x0b6a0, 0x195a6,  # 1970-1979
    0x095b0, 0x049b0, 0x0a974, 0x0a4b0, 0x0b27a, 0x06a50, 0x06d40, 0x0af46, 0x0ab60, 0x09570,  # 1980-1989
    0x04af5, 0x04970, 0x064b0, 0x074a3, 0x0ea50, 0x06b58, 0x055c0, 0x0ab60, 0x096d5, 0x092e0,  # 1990-1999
    0x0c960, 0x0d954, 0x0d4a0, 0x0da50, 0x07552, 0x056a0, 0x0abb7, 0x025d0, 0x092d0, 0x0cab5,  # 2000-2009
    0x0a950, 0x0b4a0, 0x0baa4, 0x0ad50, 0x055d9, 0x04ba0, 0x0a5b0, 0x15176, 0x052b0, 0x0a930,  # 2010-2019
    0x07954, 0x06aa0, 0x0ad50, 0x05b52, 0x04b60, 0x0a6e6, 0x0a4e0, 0x0d260, 0x0ea65, 0x0d530,  # 2020-2029
    0x05aa0, 0x076a3, 0x096d0, 0x04afb, 0x04ad0, 0x0a4d0, 0x1d0b6, 0x0d250, 0x0d520, 0x0dd45,  # 2030-2039
    0x0b5a0, 0x056d0, 0x055b2, 0x049b0, 0x0a577, 0x0a4b0, 0x0aa50, 0x1b255, 0x06d20, 0x0ada0,  # 2040-2049
    0x14b63, 0x09370, 0x049f8, 0x04970, 0x064b0, 0x168a6, 0x0ea50, 0x06b20, 0x1a6c4, 0x0aae0,  # 2050-2059
    0x0a2e0, 0x0d2e3, 0x0c960, 0x0d557, 0x0d4a0, 0x0da50, 0x05d55, 0x056a0, 0x0a6d0, 0x055d4,  # 2060-2069
    0x052d0, 0x0a9b8, 0x0a950, 0x0b4a0, 0x0b6a6, 0x0ad50, 0x055a0, 0x0aba4, 0x0a5b0, 0x052b0,  # 2070-2079
    0x0b273, 0x06930, 0x07337, 0x06aa0, 0x0ad50, 0x14b55, 0x04b60, 0x0a570, 0x054e4, 0x0d160,  # 2080-2089
    0x0e968, 0x0d520, 0x0daa0, 0x16aa6, 0x056d0, 0x04ae0, 0x0a9d4, 0x0a2d0, 0x0d150, 0x0f252,  # 2090-2099
    0x0d520,                                                                                    # 2100
]
assert len(LUNAR_INFO) == 201


def leap_month(y):
    return LUNAR_INFO[y - 1900] & 0xF


def leap_days(y):
    return (30 if (LUNAR_INFO[y - 1900] & 0x10000) else 29) if leap_month(y) else 0


def month_days(y, m):
    return 30 if (LUNAR_INFO[y - 1900] & (0x10000 >> m)) else 29


def year_days(y):
    total = 348
    i = 0x8000
    while i > 0x8:
        if LUNAR_INFO[y - 1900] & i:
            total += 1
        i >>= 1
    return total + leap_days(y)


def month_sequence(y):
    seq = []
    leap = leap_month(y)
    for m in range(1, 13):
        seq.append((m, False, month_days(y, m)))
        if leap == m:
            seq.append((m, True, leap_days(y)))
    return seq


def solar_to_lunar(y, m, d):
    base = datetime.date(1900, 1, 31)
    offset = (datetime.date(y, m, d) - base).days
    if offset < 0:
        return None
    year = 1900
    while year < 2100 and offset >= year_days(year):
        offset -= year_days(year)
        year += 1
    for lm, is_leap, length in month_sequence(year):
        if offset < length:
            return year, lm, offset + 1, is_leap
        offset -= length
    return None


CNY = {
    2000: (2, 5), 2001: (1, 24), 2002: (2, 12), 2003: (2, 1), 2004: (1, 22),
    2005: (2, 9), 2006: (1, 29), 2007: (2, 18), 2008: (2, 7), 2009: (1, 26),
    2010: (2, 14), 2011: (2, 3), 2012: (1, 23), 2013: (2, 10), 2014: (1, 31),
    2015: (2, 19), 2016: (2, 8), 2017: (1, 28), 2018: (2, 16), 2019: (2, 5),
    2020: (1, 25), 2021: (2, 12), 2022: (2, 1), 2023: (1, 22), 2024: (2, 10),
    2025: (1, 29), 2026: (2, 17), 2027: (2, 6), 2028: (1, 26), 2029: (2, 13),
    2030: (2, 3), 2031: (1, 23), 2032: (2, 11), 2033: (1, 31), 2034: (2, 19),
    2035: (2, 8),
}

fails = []
for year, (m, d) in CNY.items():
    got = solar_to_lunar(year, m, d)
    if got != (year, 1, 1, False):
        fails.append((year, m, d, got))

checks = [
    (2024, 6, 10, 2024, 5, 5),
    (2024, 9, 17, 2024, 8, 15),
    (2025, 10, 6, 2025, 8, 15),
    (2023, 9, 29, 2023, 8, 15),
    (2020, 10, 1, 2020, 8, 15),
    (2017, 10, 4, 2017, 8, 15),
    (2026, 3, 3, 2026, 1, 15),
    (2024, 2, 9, 2023, 12, 30),    # 除夕
    (2024, 2, 10, 2024, 1, 1),
    (2025, 1, 28, 2024, 12, 29),   # 除夕（2024 腊月小）
]
for sy, sm, sd, ly, lm, ld in checks:
    got = solar_to_lunar(sy, sm, sd)
    if (got[0], got[1], got[2]) != (ly, lm, ld):
        fails.append(("check", sy, sm, sd, got))

print("failures:", len(fails))
for f in fails:
    print("  ", f)
print("today 2026-12-03 ->", solar_to_lunar(2026, 12, 3))
print("2024-02-09 ->", solar_to_lunar(2024, 2, 9))
