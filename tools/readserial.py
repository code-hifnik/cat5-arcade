import sys, time, serial

s = serial.Serial()
s.port = sys.argv[1]
s.baudrate = 115200
s.timeout = 0.5
s.dtr = False
s.rts = False
s.open()
end = time.time() + float(sys.argv[2])
while time.time() < end:
    line = s.readline().decode("utf-8", "replace").strip()
    if line:
        print(line)
