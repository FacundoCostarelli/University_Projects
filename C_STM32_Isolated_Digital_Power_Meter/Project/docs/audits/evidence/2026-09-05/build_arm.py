"""Reproducción de auditoría; genera artefactos temporales, sin modificar el diseño.

English: Audit reproduction; creates temporary files, without changing the design.
"""
from pathlib import Path
import subprocess,concurrent.futures,json
root=Path(__file__).resolve().parents[4]/'firmware/stm32-f446re-power-meter';out=Path('/tmp/power-meter-arm-audit');out.mkdir(exist_ok=True)
incs=['Core/Inc','Drivers/STM32F4xx_HAL_Driver/Inc','Drivers/STM32F4xx_HAL_Driver/Inc/Legacy','Drivers/CMSIS/Device/ST/STM32F4xx/Include','Drivers/CMSIS/Include','Drivers/CMSIS/DSP/Include','Drivers/CMSIS/DSP/PrivateInclude']
flags=['-mcpu=cortex-m4','-mthumb','-mfpu=fpv4-sp-d16','-mfloat-abi=hard','-DUSE_HAL_DRIVER','-DSTM32F446xx','-DARM_MATH_CM4','-DARM_MATH_LOOPUNROLL','-std=gnu11','-Os','-ffunction-sections','-fdata-sections','-Wall','-Wextra']+['-I'+str(root/p) for p in incs]
sources=list(root.glob('Core/Src/**/*.c'))+list(root.glob('Drivers/STM32F4xx_HAL_Driver/Src/*.c'))+list(root.glob('Drivers/CMSIS/DSP/Source/**/*.c'))+list(root.glob('Core/Startup/*.s'))
def compile(p):
 o=out/('_'.join(p.relative_to(root).parts)+'.o');r=subprocess.run(['arm-none-eabi-gcc',*flags,'-c',str(p),'-o',str(o)],capture_output=True,text=True);return str(o),r.returncode,r.stdout+r.stderr
rs=list(concurrent.futures.ThreadPoolExecutor(max_workers=4).map(compile,sources));logs=''.join(x[2] for x in rs);print('sources',len(rs),'failed',sum(x[1]!=0 for x in rs))
if not any(x[1] for x in rs):
 cmd=['arm-none-eabi-gcc',*flags,'-T'+str(root/'STM32F446RETX_FLASH.ld'),'--specs=nano.specs','--specs=nosys.specs','-Wl,--gc-sections','-Wl,-Map='+str(out/'audit.map'),'-o',str(out/'audit.elf')]+[x[0] for x in rs]+['-Wl,--start-group','-lc','-lm','-Wl,--end-group']
 r=subprocess.run(cmd,capture_output=True,text=True);logs+=r.stdout+r.stderr;print('link_exit',r.returncode)
 if not r.returncode: print(subprocess.check_output(['arm-none-eabi-size',str(out/'audit.elf')],text=True))
(out/'build.txt').write_text(logs); print(logs[-6000:]);(out/'commands.json').write_text(json.dumps({'flags':flags,'sources':[str(x) for x in sources]},indent=2))
