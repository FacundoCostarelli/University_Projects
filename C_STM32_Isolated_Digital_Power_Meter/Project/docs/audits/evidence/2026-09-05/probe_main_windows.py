"""Reproducción de auditoría; genera artefactos temporales, sin modificar el diseño.

English: Audit reproduction; creates temporary files, without changing the design.
"""
from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[4];fw=root/'firmware/stm32-f446re-power-meter';out=root/'docs/audits/evidence/2026-09-05';tmp=Path('/tmp/power-meter-main-probe');tmp.mkdir(exist_ok=True)
(tmp/'stm32f4xx_hal.h').write_text('#pragma once\n#include <stdint.h>\ntypedef struct {int dummy;} UART_HandleTypeDef;\ntypedef struct {int dummy;} ADC_HandleTypeDef;\ntypedef struct {int dummy;} DMA_HandleTypeDef;\ntypedef int HAL_StatusTypeDef;\n')
s=(fw/'Core/Src/main.c').read_text()
def function(name):
 start=s.index('static '+name);brace=s.index('{',start);depth=1;i=brace+1
 while depth:
  depth+=(s[i]=='{')-(s[i]=='}');i+=1
 return s[start:i]
# Seleccionar las definiciones, después de los prototipos. / Select the definitions, after the prototypes.
s=s[s.index('/* USER CODE BEGIN 0 */'):]
functions=function('uint32_t base_measurement_flags(void)')+'\n'+function('void process_adc_block(const AdcAcquisitionBlock *block)')
original=(fw/'Core/Src/main.c').read_text();defines=original[original.index('#define ADC_CHANNEL_COUNT'):original.index('/* USER CODE END PD */')];pv=original.split('/* USER CODE BEGIN PV */')[1].split('/* USER CODE END PV */')[0]
c='''#include <stdio.h>
#include <string.h>
#include "adc_acquisition.h"
#include "signal_processor.h"
#include "telemetry.h"
static void display_adapter_publish(const TelemetryPowerMeasurement *m,uint32_t t) {(void)m;(void)t;}
volatile uint32_t adc_acquisition_overrun_count;
static unsigned count;
static unsigned reports;
static unsigned resets;
void signal_processor_reset(SignalProcessor *p) {(void)p;count=0;resets++;}
bool signal_processor_process_interleaved(SignalProcessor *p,const uint16_t *v,uint32_t n,uint32_t *offset) {(void)p;(void)v;unsigned old=count;count+=n;if(count>=2000){count-=2000;*offset=2000-old;return true;}return false;}
bool signal_processor_take_results(SignalProcessor *p,AdcRmsResult *r,uint8_t n) {(void)p;memset(r,0,n*sizeof(*r));return true;}
bool signal_processor_take_power_quality(SignalProcessor *p,SignalPowerQualityResult *r) {(void)p;memset(r,0,sizeof(*r));r->voltage_thd_valid=r->current_thd_valid=true;return true;}
bool telemetry_queue_samples(const uint16_t *s,uint8_t c,uint16_t n,uint32_t rate,uint8_t bits,uint32_t t) {(void)s;(void)c;(void)n;(void)rate;(void)bits;(void)t;return true;}
bool telemetry_queue_power_measurement(const TelemetryPowerMeasurement *m,uint32_t t) {printf("measurement=%u start_us=%u voltage_clipped=%u flags=%08x\\n",++reports,t,(unsigned)((m->flags&MEAS_FLAG_VOLTAGE_CLIPPED)!=0),m->flags);return true;}
'''+defines+pv+functions+'''
int main(void){
uint16_t samples[256];for(unsigned i=0;i<256;i++)samples[i]=2048;
measurement_flags=base_measurement_flags();
for(unsigned b=0;b<32;b++) {AdcAcquisitionBlock block={samples,128,2,10000,b*12800};if(b==15)samples[160]=4095;process_adc_block(&block);samples[160]=2048;}
printf("Clipping input was only global sample 2000 (first sample of window 2).\\n");
count=0;reports=0;rms_window_timestamp_us=400000;adc_acquisition_overrun_count=1;
for(unsigned b=0;b<16;b++){AdcAcquisitionBlock block={samples,128,2,10000,1000000+b*12800};process_adc_block(&block);}
printf("After reset input starts at 1000000 us, resets=%u.\\n",resets);
return 0;
}'''
(tmp/'probe.c').write_text(c);r=subprocess.run(['gcc','-std=c11','-I'+str(tmp),'-I'+str(fw/'Core/Inc'),str(tmp/'probe.c'),'-o',str(tmp/'probe')],capture_output=True,text=True)
if r.returncode:print(r.stderr)
else:
 r=subprocess.run([str(tmp/'probe')],capture_output=True,text=True);print(r.stdout);(out/'main-window-probe.txt').write_text(r.stdout)
