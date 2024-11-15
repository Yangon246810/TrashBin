from threading import Timer
import time
import cv2
import myClassifier as myClassifier
from myClassifier import standby, processing_id, processed_datas

play = True

class Window:
    def __init__(self,x,y,w,h):
        self.x = x
        self.y = y
        self.w = w
        self.h = h

class Displayer:
    def __init__(self,interval=1000):
        self.show_id = 0
        self.interval = interval
        self.num = 1
        self.last_processing_id = 0
        self.class_map = {1:"有害垃圾",2:"厨余垃圾",3:"其他垃圾",4:"可回收垃圾"}
        self.state = "处理中"

    def callback(self):
        self.show_id += 1
        self.state = "处理中"

    def search_update(self,this_processing_id):
        if this_processing_id != self.last_processing_id:
            self.state = "成功"
            t = Timer(self.interval,self.callback)
            t.start()
        self.last_processing_id = this_processing_id

    def get_text(self,frame):
        if self.show_id < len(processed_datas):
            frame = cv2.putText(frame, f"{self.show_id} {self.class_map[processed_datas[self.show_id]]} {self.num} {self.state}", (0, 0), cv2.FONT_HERSHEY_SIMPLEX, 0.75,
                            (0, 0, 255), 2)
        return frame



def show_vidio(window, cap_num,video_path):
    """
    .   @brief 循环显示视频
    .   @param 窗口对象
    .   @param 摄像头编号
    .   @param 视频文件地址
    """
    cv2.namedWindow("video",cv2.WINDOW_NORMAL)
    cv2.moveWindow('video', window.x, window.y)
    cv2.resizeWindow("video",window.w,window.h)
    global play
    while play:
        if myClassifier.standby == True:
            video = cv2.VideoCapture(video_path)
            fps = video.get(cv2.CAP_PROP_FPS)
            if not video.isOpened():
                print("打开视频失败。")
                exit()
            else:
                while True:
                    ret,frame = video.read()
                    frame = cv2.resize(frame,(window.w,window.h))
                    if not ret:
                        print("读取帧失败，本轮视频播放结束。")
                        break
                    cv2.imshow("video",frame)
                    wait = int(1/fps*1000)
                    if cv2.waitKey(wait) == ord("q"):
                        video.release()
                        play = False
                        break
                    if myClassifier.standby == False:
                        video.release()
                        break
        else:
            video = cv2.VideoCapture(cap_num)
            fps = video.get(cv2.CAP_PROP_FPS)
            displayer = Displayer()
            if not video.isOpened():
                print("打开视频失败。")
                exit()
            else:
                while True:
                    ret, frame = video.read()
                    frame = cv2.resize(frame, (window.w, window.h))
                    displayer.search_update(processing_id)
                    displayer.get_text(frame)
                    if not ret:
                        print("读取帧失败，摄像头异常。")
                        break
                    cv2.imshow("video", frame)
                    wait = int(1 / fps * 1000)
                    if cv2.waitKey(wait) == ord("q"):
                        video.release()
                        play = False
                        break
                    if myClassifier.standby == True:
                        video.release()
                        break


if __name__ == "__main__":
    # 创建第一个窗口
    win1 = Window(0,0,1920,1080)
    show_vidio(win1,0,"test.mp4")
    cv2.destroyAllWindows()
