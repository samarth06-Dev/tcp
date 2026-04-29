@echo off
cd /d "C:\Users\Sam\OneDrive\Documents\PCCOE\cntl assign\code"
(
echo 1
echo C:\Users\Sam\OneDrive\Documents\PCCOE\cntl assign\code\sample.txt
) | tcp_client.exe
pause
