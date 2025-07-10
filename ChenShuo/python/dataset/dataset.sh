#!/bin/bash
# 如果只输入一个参数且它是文件夹，则将其下的所有子文件夹作为参数
if [ "$#" -eq 1 ] && [ -d "$1" ]; then
    set -- "$1"/*
else
    echo "用法: $0 <文件夹>"
    exit 1
fi

for dir in "$@"; do
    if [ -d "$dir" ]; then
        echo "处理: $dir 中"
    else
        echo "跳过: $dir (不是一个文件夹)"
        continue
    fi

    cd "$dir" || continue

    # 检查并重命名已存在的img和label文件夹
    for sub in img label; do
        if [ -d "$sub" ]; then
            mv "$sub" "${sub}_"
        fi
        mkdir "$sub"
    done

    # 移动json和jpg文件
    find . -type f -name "*.json" ! -path "./label/*" -exec mv {} label/ \;
    find . -type f -name "*.jpg" ! -path "./img/*" -exec mv {} img/ \;
    
    # 删除除了img和label之外的所有子文件夹和文件
    find . -mindepth 1 -maxdepth 1 ! -name 'img' ! -name 'label' -exec rm -rf {} +
    cd - >/dev/null
done