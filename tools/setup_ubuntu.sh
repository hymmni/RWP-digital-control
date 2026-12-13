#!/bin/bash
# 새 우분투 PC 준비: 컴파일러, 빌드/굽기 도구, USB 권한. 한 번만 실행하면 된다.
#   bash tools/setup_ubuntu.sh      (중간에 sudo 비밀번호를 물어봄)
set -e
cd "$(dirname "$0")"
sudo apt-get update
sudo apt-get install -y git cmake ninja-build gcc gcc-arm-none-eabi libnewlib-arm-none-eabi dfu-util python3
sudo install -m 644 49-stm32.rules /etc/udev/rules.d/49-stm32.rules
sudo udevadm control --reload-rules
sudo udevadm trigger
echo
echo "완료. 보드가 이미 꽂혀 있었다면 USB 를 뺐다 다시 꽂으세요."
