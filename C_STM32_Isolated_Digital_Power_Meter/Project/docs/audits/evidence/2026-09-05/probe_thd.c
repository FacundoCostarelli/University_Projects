#include "signal_processor.h"
#include <math.h>
#include <stdio.h>
static SignalProcessor p;
static uint16_t data[4000];
int main(void) {
float frequencies[]={30,49,50,51,60,99,100};
for (unsigned k=0;k<7;k++) {
SignalChannelConfig cfg[2]={{10000,3.3,4095,2000,{1,-1.65}},{10000,3.3,4095,2000,{1,-1.65}}};
signal_processor_init(&p,cfg,2);
for(unsigned i=0;i<2000;i++) {float phase=6.283185307179586f*frequencies[k]*i/10000; data[2*i]=(uint16_t)lroundf(2048+1000*sinf(phase)+100*sinf(3*phase)); data[2*i+1]=data[2*i];}
unsigned offset; SignalPowerQualityResult r; AdcRmsResult rms[2];
signal_processor_process_interleaved(&p,data,2000,&offset);signal_processor_take_power_quality(&p,&r);signal_processor_take_results(&p,rms,2);
printf("f=%.1f estimated=%.6f THD=%.7f expected=0.1 valid=%d\n",frequencies[k],rms[0].frequency_hz,r.voltage_thd,r.voltage_thd_valid);
}
return 0;
}