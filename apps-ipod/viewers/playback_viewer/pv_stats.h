/* Calendar date conversion helpers (days since epoch <-> civil Y/M/D). */
#ifndef PV_STATS_H
#define PV_STATS_H

void pv_civil_from_days(long z, int *y, int *m, int *d);
long pv_days_from_civil(int y, int m, int d);

#endif /* PV_STATS_H */
