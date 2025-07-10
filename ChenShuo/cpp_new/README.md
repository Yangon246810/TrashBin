# 如何安装这款相机的SDK和Viewer
## Ubuntu:
注册服务器的公钥
```
sudo apt-key adv --keyserver keyserver.ubuntu.com --recv-key F6E65AC044F831AC80A06380C8B3A55A6F3EFCDE || sudo apt-key adv --keyserver hkp://keyserver.ubuntu.com:80 --recv-key F6E65AC044F831AC80A06380C8B3A55A6F3EFCDE
```
将服务器加入到repo列表

```
sudo add-apt-repository "deb https://librealsense.intel.com/Debian/apt-repo $(lsb_release -cs) main" -u
```
关掉电脑的BIOS的安全启动(secure boot)选项(disable)
```
sudo apt-get install librealsense2-dkms
sudo apt-get install librealsense2-utils
```
输入
```
realsense-viewer
```
即可调用Viewer