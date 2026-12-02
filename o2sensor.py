from machine import Pin, I2C
import time

OXYGEN_DATA_REG = 0x03   # 3 bytes: integer, tenths, hundredths
USER_SET_REG    = 0x08   # calibrate against a known O2 % (e.g. 20.9 in air)
GET_KEY_REG     = 0x0A   # stored calibration key


class OxygenSensor:
    def __init__(self, i2c, addr=0x73):
        self.i2c = i2c
        self.addr = addr
        self.key = 20.9 / 120.0
        self.load_key()

    def load_key(self):
        k = self.i2c.readfrom_mem(self.addr, GET_KEY_REG, 1)[0]
        self.key = (20.9 / 120.0) if k == 0 else k / 1000.0

    def read(self, samples=10):
        total = 0.0
        for _ in range(samples):
            b = self.i2c.readfrom_mem(self.addr, OXYGEN_DATA_REG, 3)
            total += self.key * (b[0] + b[1] / 10.0 + b[2] / 100.0)
            time.sleep_ms(50)
        return total / samples

    def calibrate(self, vol=20.9):
        """Run in clean fresh air (20.9%) after warm-up."""
        self.i2c.writeto_mem(self.addr, USER_SET_REG, bytes([int(vol * 10)]))
        time.sleep_ms(100)
        self.load_key()


i2c = I2C(scl=Pin(5), sda=Pin(4), freq=100000)
print("I2C devices:", [hex(a) for a in i2c.scan()])

sensor = OxygenSensor(i2c, addr=0x73)   # match your DIP switch setting

counter = 0

while counter < 60:
    print("O2: %.2f %%vol" % sensor.read())
    counter += 1
    time.sleep(1)

sensor.calibrate(20.9)
print("calibrating...")

while True:
    print("O2: %.2f %%vol" % sensor.read())
    time.sleep(1)