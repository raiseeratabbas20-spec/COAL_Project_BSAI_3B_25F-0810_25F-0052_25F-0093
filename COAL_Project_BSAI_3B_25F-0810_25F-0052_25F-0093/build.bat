@echo off
nasm -f bin src/mario.asm -o MARIO.COM
if errorlevel 1 exit /b 1
echo Build successful: MARIO.COM created.
