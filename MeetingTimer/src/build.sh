python -m ziglang cc -target x86_64-windows-gnu -O2 -Wl,--subsystem,windows -lgdi32 -luser32 -s "$@" -o 会议汇报倒计时.exe
