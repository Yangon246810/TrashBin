import cv2

from main import *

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
    test_send_warning_or_error("w")
    # cap = cv2.VideoCapture(0)
    # fps = cap.get(cv2.CAP_PROP_FPS)
    # while cap.isOpened():
    #     ret, frame = cap.read()
    #     if not ret:
    #         print("读取帧失败，摄像头异常。")
    #         continue
    #     frame = cv2.resize(frame,(640,640))
    #     result = []
    #     ort_session = onnxruntime.InferenceSession(
    #         '/home/shuo/Desktop/test/trash_classification/ChenShuo/train/test.onnx')
    #     input_name = ort_session.get_inputs()[0].name
    #     output_name = ort_session.get_outputs()[0].name
    #     outputs = ort_session.run([output_name], {
    #         input_name: cv2.dnn.blobFromImage(frame, 1 / 255.0, (640, 640), swapRB=True, crop=True)})
    #     for output in outputs[0][0].T:
    #         x, y, w, h, confidence, *class_probs = output
    #         if confidence >= 0.05:
    #             y = y + h / 2.0
    #             c = np.argmax(class_probs)
    #             f_c = 0
    #             if c == 0 | c == 1 | c == 11 | c == 12:
    #                 f_c = 1
    #             elif c == 4 | c == 5 | c == 6:
    #                 f_c = 2
    #             elif c == 7 | c == 8 | c == 10:
    #                 f_c = 3
    #             elif c == 2 | c == 3 | c == 9:
    #                 f_c = 4
    #             result.append({"x": x, "y": y, "c": c})
    #             print(f"confidence:{confidence} x:{x},y:{y},c:{c}")
    #             cv2.rectangle(frame, (int(x - w / 2.0), int(y - h)), (int(x + w / 2.0), int(y)),
    #                           (255, 255, 255), 2)
    #             cv2.putText(frame, str(c), (int(x - w / 2.0), int(y - h / 2.0)), cv2.FONT_HERSHEY_SIMPLEX, 1,
    #                         (255, 255, 255))
    #     cv2.imshow("classification", frame)
    #     cv2.waitKey(int(1000.0 / fps))

    # video = cv2.VideoCapture("/home/shuo/Desktop/test/trash_classification/ChenShuo/train/2.mp4")
    # fps = video.get(cv2.CAP_PROP_FPS)
    # if not video.isOpened():
    #     print("打开视频失败。")
    #     exit()
    # else:
    #     while True:
    #         ret, frame = video.read()
    #         if not ret:
    #             print("读取帧失败，本轮视频播放结束。")
    #             break
    #         frame = cv2.resize(frame, (640, 640))
    #         result = []
    #         ort_session = onnxruntime.InferenceSession(
    #             '/ChenShuo/python源代码（包括训练代码）/test.onnx')
    #         input_name = ort_session.get_inputs()[0].name
    #         output_name = ort_session.get_outputs()[0].name
    #         outputs = ort_session.run([output_name], {
    #             input_name: cv2.dnn.blobFromImage(frame.astype('float32'), 1/255.0, (640, 640), swapRB=False, crop=False)})
    #         for output in outputs[0][0].T:
    #             x, y, w, h, confidence, *class_probs = output
    #             if confidence >= 0.5:
    #                 y = y + h / 2.0
    #                 c = np.argmax(class_probs)
    #                 f_c = 0
    #                 if c == 0 | c == 1 | c == 11 | c == 12:
    #                     f_c = 1
    #                 elif c == 4 | c == 5 | c == 6:
    #                     f_c = 2
    #                 elif c == 7 | c == 8 | c == 10:
    #                     f_c = 3
    #                 elif c == 2 | c == 3 | c == 9:
    #                     f_c = 4
    #                 result.append({"x": x, "y": y, "c": c})
    #                 print(f"confidence:{confidence} x:{x},y:{y},c:{c}")
    #                 cv2.rectangle(frame, (int(x - w / 2.0), int(y - h)), (int(x + w / 2.0), int(y)),
    #                               (255, 255, 255), 2)
    #                 cv2.putText(frame, str(c), (int(x - w / 2.0), int(y - h / 2.0)), cv2.FONT_HERSHEY_SIMPLEX, 1,
    #                             (255, 255, 255))
    #         cv2.imshow("classification", frame)
    #         cv2.waitKey(int(1000.0 / fps))