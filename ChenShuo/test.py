from myClassifier import *

def test_send_warning_or_error(signal):
    ser = serial_init("/dev/ttyUSB0", 115200, 0.5)
    try:
        while True:
            print(send_warning_or_error(signal,ser))
    except KeyboardInterrupt:
        print("程序被中断")
        ser.close()
    except serial.serialutil.SerialException:
        print("CH340被拔")
        ser.close()


if __name__ == "__main__":
    # sudo chmod 666 /dev/ttyUSB0
    test_send_warning_or_error('e')