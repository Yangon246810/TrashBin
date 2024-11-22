from threading import Timer,Thread
from multiprocessing import Process
from myLib import *

if __name__ == "__main__":
    # 创建窗口
    # win = Window(0,0,1920,1080)
    win = Window(0,0,192,108)
    # 相对路径填相对于这个main.py文件的路径，不要填相对根路径
    # thread_show_video_and_result = Thread(target=show_vidio,args=(win,0,"video.mp4"))
    # thread_serial = Thread(target=send_data,args=("/dev/ttyUSB0", 115200, 0.5))
    # thread_show_video_and_result.start()
    # thread_serial.start()
    # thread_show_video_and_result.join()
    # thread_serial.join()
    # 相对路径填相对于这个main.py文件的路径，不要填相对根路径
    process_show_video_and_result = Process(target=show_vidio,args=(win,0,"video.mp4"))
    process_serial = Process(target=send_data, args=("/dev/ttyUSB0", 115200, 0.5))
    process_show_video_and_result.start()
    process_serial.start()
    process_show_video_and_result.join()
    process_serial.join()


