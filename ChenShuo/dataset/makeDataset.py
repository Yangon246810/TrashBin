import cv2
import os

def collect_imgs(cap_num,filename,suffix='.jpg',img_num = 0,fps=0,isWrite=True):
    capture = cv2.VideoCapture(cap_num)
    if not os.path.exists(filename):
        os.makedirs(filename)
    if fps == 0:
        fps = capture.get(cv2.CAP_PROP_FPS)
    if not capture.isOpened():
        print("打开视频失败。")
        exit()
    else:
        while True:
            ret,frame = capture.read()
            if not ret:
                print("读取帧失败。")
                break
            cv2.imshow("video",frame)
            if filename[-1]!='/':
                filename+='/'
            if isWrite:
                cv2.imwrite(filename+str(img_num)+suffix,frame)
            img_num+=1
            wait = int(1/fps*1000)
            if cv2.waitKey(wait) == ord("q"):
                break
        capture.release()

if __name__ == "__main__":
    collect_imgs(2,"./imgs3",fps=4)
    """
    # 清空文件夹
    os.chdir("./imgs")
    os.system("rm *")    
    """

