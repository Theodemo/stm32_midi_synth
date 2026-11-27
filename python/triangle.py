#!/usr/bin/python
 
import numpy as np
import matplotlib.pyplot as plt
from scipy import signal
import sys
#=======================================================================
# GENERATION POINTS SINUS - Mise en Forme dans sinus.txt
#=======================================================================
N=1000 # Nb points
theta=np.linspace(0.,1,N)
print(theta)
SINUS_F32=signal.sawtooth(2 * np.pi*theta,width=0.5)
SINUS_INT=np.round(2**14*signal.sawtooth(2 * np.pi*theta,width=0.5))
print(SINUS_F32)
print(SINUS_INT)
 
plt.subplot(211)
plt.grid()
plt.plot(theta,SINUS_F32,label="float")
plt.ylabel("$\sin(\Theta)$")
plt.xlabel("$\Theta$")
plt.legend()
plt.subplot(212)
plt.grid()
plt.plot(theta,SINUS_INT,label="int")
plt.ylabel("$\sin(\Theta)$")
plt.xlabel("$\Theta$")
plt.legend()
plt.show()
 
fd = open("triangle.txt", "a")
fd.truncate(0)
print("float32_t sinus_f32[%d]=\n{" % N, file=fd)
for i in range(N):
    print("%f," % SINUS_F32[i], file=fd)
print("};\n", file=fd)
 
print("int16_t sinus_int[%d]=\n{" % N, file=fd)
for i in range(N):
    print("%f," % SINUS_INT[i], file=fd)
print("};\n", file=fd)
fd.close()
