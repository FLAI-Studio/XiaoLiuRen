#ifndef LUNARDATE_H
#define LUNARDATE_H

#include <QDate>
#include <QString>

// 公历 -> 农历（1900-2100）。
// 数据表每一年一个 20 位编码：bit 16 = 闰月大小，bit 15..4 = 1..12 月大小，
// bit 3..0 = 闰哪个月（0 表示无闰月）。
// 表的正确性由 tools/validate_lunar.py 用 2000-2035 年春节及端午/中秋等日期校验。
namespace lunar {

inline constexpr int LUNAR_INFO[201] = {
    0x04bd8, 0x04ae0, 0x0a570, 0x054d5, 0x0d260, 0x0d950, 0x16554, 0x056a0, 0x09ad0, 0x055d2, // 1900-1909
    0x04ae0, 0x0a5b6, 0x0a4d0, 0x0d250, 0x1d255, 0x0b540, 0x0d6a0, 0x0ada2, 0x095b0, 0x14977, // 1910-1919
    0x04970, 0x0a4b0, 0x0b4b5, 0x06a50, 0x06d40, 0x1ab54, 0x02b60, 0x09570, 0x052f2, 0x04970, // 1920-1929
    0x06566, 0x0d4a0, 0x0ea50, 0x06e95, 0x05ad0, 0x02b60, 0x186e3, 0x092e0, 0x1c8d7, 0x0c950, // 1930-1939
    0x0d4a0, 0x1d8a6, 0x0b550, 0x056a0, 0x1a5b4, 0x025d0, 0x092d0, 0x0d2b2, 0x0a950, 0x0b557, // 1940-1949
    0x06ca0, 0x0b550, 0x15355, 0x04da0, 0x0a5b0, 0x14573, 0x052b0, 0x0a9a8, 0x0e950, 0x06aa0, // 1950-1959
    0x0aea6, 0x0ab50, 0x04b60, 0x0aae4, 0x0a570, 0x05260, 0x0f263, 0x0d950, 0x05b57, 0x056a0, // 1960-1969
    0x096d0, 0x04dd5, 0x04ad0, 0x0a4d0, 0x0d4d4, 0x0d250, 0x0d558, 0x0b540, 0x0b6a0, 0x195a6, // 1970-1979
    0x095b0, 0x049b0, 0x0a974, 0x0a4b0, 0x0b27a, 0x06a50, 0x06d40, 0x0af46, 0x0ab60, 0x09570, // 1980-1989
    0x04af5, 0x04970, 0x064b0, 0x074a3, 0x0ea50, 0x06b58, 0x055c0, 0x0ab60, 0x096d5, 0x092e0, // 1990-1999
    0x0c960, 0x0d954, 0x0d4a0, 0x0da50, 0x07552, 0x056a0, 0x0abb7, 0x025d0, 0x092d0, 0x0cab5, // 2000-2009
    0x0a950, 0x0b4a0, 0x0baa4, 0x0ad50, 0x055d9, 0x04ba0, 0x0a5b0, 0x15176, 0x052b0, 0x0a930, // 2010-2019
    0x07954, 0x06aa0, 0x0ad50, 0x05b52, 0x04b60, 0x0a6e6, 0x0a4e0, 0x0d260, 0x0ea65, 0x0d530, // 2020-2029
    0x05aa0, 0x076a3, 0x096d0, 0x04afb, 0x04ad0, 0x0a4d0, 0x1d0b6, 0x0d250, 0x0d520, 0x0dd45, // 2030-2039
    0x0b5a0, 0x056d0, 0x055b2, 0x049b0, 0x0a577, 0x0a4b0, 0x0aa50, 0x1b255, 0x06d20, 0x0ada0, // 2040-2049
    0x14b63, 0x09370, 0x049f8, 0x04970, 0x064b0, 0x168a6, 0x0ea50, 0x06b20, 0x1a6c4, 0x0aae0, // 2050-2059
    0x0a2e0, 0x0d2e3, 0x0c960, 0x0d557, 0x0d4a0, 0x0da50, 0x05d55, 0x056a0, 0x0a6d0, 0x055d4, // 2060-2069
    0x052d0, 0x0a9b8, 0x0a950, 0x0b4a0, 0x0b6a6, 0x0ad50, 0x055a0, 0x0aba4, 0x0a5b0, 0x052b0, // 2070-2079
    0x0b273, 0x06930, 0x07337, 0x06aa0, 0x0ad50, 0x14b55, 0x04b60, 0x0a570, 0x054e4, 0x0d160, // 2080-2089
    0x0e968, 0x0d520, 0x0daa0, 0x16aa6, 0x056d0, 0x04ae0, 0x0a9d4, 0x0a2d0, 0x0d150, 0x0f252, // 2090-2099
    0x0d520,                                                                                   // 2100
};

struct LunarDate {
    int year = 0;
    int month = 0;
    int day = 0;
    bool leap = false;
    bool valid() const { return year != 0; }
};

inline int leapMonth(int year) { return LUNAR_INFO[year - 1900] & 0xF; }

inline int leapDays(int year)
{
    if (leapMonth(year) == 0)
        return 0;
    return (LUNAR_INFO[year - 1900] & 0x10000) ? 30 : 29;
}

inline int monthDays(int year, int month)
{
    return (LUNAR_INFO[year - 1900] & (0x10000 >> month)) ? 30 : 29;
}

inline int yearDays(int year)
{
    int total = 348;
    for (int bit = 0x8000; bit > 0x8; bit >>= 1) {
        if (LUNAR_INFO[year - 1900] & bit)
            ++total;
    }
    return total + leapDays(year);
}

inline LunarDate fromSolar(const QDate& solar)
{
    LunarDate result;
    const QDate base(1900, 1, 31); // 1900 年正月初一
    if (!solar.isValid() || solar < base || solar.year() > 2100)
        return result;

    int offset = static_cast<int>(base.daysTo(solar));
    int year = 1900;
    while (year < 2100 && offset >= yearDays(year)) {
        offset -= yearDays(year);
        ++year;
    }

    const int leap = leapMonth(year);
    for (int month = 1; month <= 12; ++month) {
        const int normal = monthDays(year, month);
        if (offset < normal) {
            result.year = year;
            result.month = month;
            result.day = offset + 1;
            result.leap = false;
            return result;
        }
        offset -= normal;

        if (leap == month) {
            const int extra = leapDays(year);
            if (offset < extra) {
                result.year = year;
                result.month = month;
                result.day = offset + 1;
                result.leap = true;
                return result;
            }
            offset -= extra;
        }
    }
    return result;
}

inline QString monthName(int month)
{
    static const char* const names[13] = {"",
                                          "正月", "二月", "三月", "四月", "五月", "六月",
                                          "七月", "八月", "九月", "十月", "冬月", "腊月"};
    if (month < 1 || month > 12)
        return QString();
    return QString::fromUtf8(names[month]);
}

inline QString dayName(int day)
{
    static const char* const digits[11] = {"", "一", "二", "三", "四", "五",
                                           "六", "七", "八", "九", "十"};
    if (day < 1 || day > 30)
        return QString();
    if (day == 10)
        return QString::fromUtf8("初十");
    if (day == 20)
        return QString::fromUtf8("二十");
    if (day == 30)
        return QString::fromUtf8("三十");
    const QString prefix = day < 10 ? QString::fromUtf8("初")
                                    : (day < 20 ? QString::fromUtf8("十")
                                                : QString::fromUtf8("廿"));
    return prefix + QString::fromUtf8(digits[day % 10]);
}

inline QString toString(const LunarDate& date)
{
    if (!date.valid())
        return QString();
    return (date.leap ? QString::fromUtf8("闰") : QString()) + monthName(date.month)
           + dayName(date.day);
}

} // namespace lunar

#endif // LUNARDATE_H
