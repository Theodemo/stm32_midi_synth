#!/usr/bin/python
#jupyter-qtconsole

import numpy as np
from scipy.signal import dlti
from control import *
from scipy import signal
from scipy.signal import freqz, get_window
import matplotlib.pyplot as plt
import sys

#=================================================
#  		CAHIER DES CHARGES
#=================================================
sample_rate=44100.0
Filter_Order = 4
Filter_Type='low' # low / high / bandpass / bandstop
cutoff_1_hz = 0   # 0.0 if low or high pass filter
cutoff_2_hz = 440.0
numtaps = Filter_Order  # Length of the filter (number of coefficients, i.e. the filter order + 1)
#=================================================
#       CALCUL DES COEFFICIENTS
#=================================================
b,a = signal.iirfilter(numtaps, cutoff_2_hz, btype=Filter_Type,
analog=False, ftype='butter', fs=44100,
)
                       
print(b)    
print(a)            





