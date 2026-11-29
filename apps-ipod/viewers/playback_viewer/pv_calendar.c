/* Minimal civil-date calendar helpers kept for listen_stats / reading_stats
 * after removing the Playback Report viewer. GPL v2+. */
#include "pv_stats.h"

void pv_civil_from_days(long z, int *y, int *m, int *d)
{
    long era, doe, yoe, yr, doy, mp;

    z += 719468;
    era = (z >= 0 ? z : z - 146096) / 146097;
    doe = z - era * 146097;
    yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    yr  = yoe + era * 400;
    doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    mp  = (5 * doy + 2) / 153;

    if (d)
        *d = (int)(doy - (153 * mp + 2) / 5 + 1);
    if (m)
        *m = (int)(mp + (mp < 10 ? 3 : -9));
    if (y)
        *y = (int)(yr + ((mp + (mp < 10 ? 3 : -9)) <= 2 ? 1 : 0));
}

long pv_days_from_civil(int y, int m, int d)
{
    long era, yoe, doy, doe;

    y -= (m <= 2) ? 1 : 0;
    era = (y >= 0 ? y : y - 399) / 400;
    yoe = y - era * 400;
    doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}
