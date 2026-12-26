#!/bin/bash
for i in {0..255}; do
  printf '\033[38;5;%sm\033[48;5;%sm %3d \033[0m' "$((255 - i))" "$i" "$i"
  [ $(( (i + 1) % 16 )) -eq 0 ] && echo
done
