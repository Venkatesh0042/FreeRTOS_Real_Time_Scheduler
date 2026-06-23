#ifndef SYSTICK_H
#define SYSTICK_H

void systick_dwt_init(void);
void vConfigureTimerForRunTimeStats(void);
unsigned long ulGetRunTimeCounterValue(void);

#endif /* SYSTICK_H */
