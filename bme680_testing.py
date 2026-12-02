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