"""Reproducción de auditoría; genera artefactos temporales, sin modificar el diseño.

English: Audit reproduction; creates temporary files, without changing the design.
"""
from pathlib import Path
import subprocess,sys,os,json,math,tempfile
repo=Path(__file__).resolve().parents[4];out=repo/'docs/audits/evidence/2026-09-05';sys.path.insert(0,str(repo/'software/uart_adc_viewer'));os.environ['QT_QPA_PLATFORM']='offscreen'
from adc_viewer.protocol import StreamDecoder,SampleFrame,MeasurementFrame
from adc_viewer.config import AppConfig
from adc_viewer.main_window import MainWindow
from PyQt6.QtCore import QSettings
from PyQt6.QtWidgets import QApplication
app=QApplication([])
with tempfile.TemporaryDirectory() as t:
 w=MainWindow(AppConfig(QSettings(t+'/settings.ini',QSettings.Format.IniFormat)))
 w.config.values['magnitudes']['voltage_unit']='mV'
 w._measurement(MeasurementFrame(1,0,1.5,1.4,0.1,50.0))
 res={'unit_mV_for_1_5_V':w.metric_values['rms'].text()}
 w._append_block(SampleFrame(1,0,10000,2,1,12,(100,101)))
 w._append_block(SampleFrame(2,12800,10000,2,1,12,(200,201)))
 res['gap_buffers']=w.buffers[0].tail(4).tolist();res['gap_lost']=w.stats.lost
 w.close()
dec=StreamDecoder()
for _ in range(256):dec.feed(b'A'*4096)
res['undelimited_bytes_retained']=len(dec.buffer);res['undelimited_errors']=dec.errors
r=1e4;c1=4.7e-9;c2=2.2e-9;f0=1/(2*math.pi*r*math.sqrt(c1*c2));q=math.sqrt(c1/c2)/2
res['filter_ideal']={'f0_Hz':f0,'Q':q,'attenuation_dB':{str(f):20*math.log10(1/math.sqrt((1-(f/f0)**2)**2+(f/(f0*q))**2)) for f in [50,2000,2500,5000,7500,8000]}}
res['R15_220Vrms']={'Vrms':220*30e6/40e6,'Vpeak':220*math.sqrt(2)*30e6/40e6,'watts':(220/40e6)**2*30e6}
(out/'probes.json').write_text(json.dumps(res,indent=2));print(json.dumps(res,indent=2))
