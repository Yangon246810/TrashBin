import threading
import cv2

class Window:
    def __init__(self,x,y,w,h):
        self.x = x
        self.y = y
        self.w = w
        self.h = h

def show_vidio(window, video_path):
    """
    .   @brief 循环显示视频
    .   @param 窗口对象
    .   @param 视频文件地址
    """
    play = True
    cv2.namedWindow("video",cv2.WINDOW_NORMAL)
    cv2.moveWindow('Video', window.x, window.y)
    cv2.resizeWindow("video",window.w,window.h)

    while play:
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
                    play = False
                    break
        video.release()



if __name__ == "__main__":
    # 创建第一个窗口
    win1 = Window(0,0,int(0.6*1920),1080)
    show_vidio(win1,"test.mp4")

