@echo off
title ToxAlert TN - Local Server
echo ========================================================
echo   Starting ToxAlert TN Server on http://localhost:5000
echo   Microphone and Web Speech API fully enabled!
echo ========================================================
echo.
start http://localhost:5000/chatbot.html
node server.js
pause
