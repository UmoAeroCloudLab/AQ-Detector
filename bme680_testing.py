"""
Using robert-hh's BME680 MicroPython driver,
the bme680.py file from github.com/robert-hh/BME680-Micropython,
compiled to bme680.mpy with mpy-cross so it fits in the ESP8266's limited RAM.
On the board it's the 4708-byte bme680.mpy.
(Using mpremote for connection through terminal.)

30 minute warm up for every use.
"""

import gc
gc.collect()

import time
from machine import Pin, SoftI2C
from bme680 import BME680_I2C

i2c = SoftI2C(scl=Pin(5), sda=Pin(4), freq=10000, timeout=100000)
bme = BME680_I2C(i2c, address=0x77)

while True:
    try:
        print("Temperature =", round(bme.temperature, 1), "\u00b0C", round((bme.temperature*9/5)+32, 1), "\u00b0F")
        print("Pressure =", round(bme.pressure, 2), "kPa")
        print("Humidity =", round(bme.humidity, 2), "%")
        print("Gas =", bme.gas)
        print()
    except Exception as e:
        print("Failed to perform reading :(", e)
    time.sleep(5)
