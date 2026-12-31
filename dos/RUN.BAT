@echo off
set PATH=b:\bin
b:\bin\bcc @CHECK.CFG CHECK.C > CHECK.LOG
b:\bin\bcc @CHECK.CFG D5.C > D5.LOG
b:\bin\bcc @VCHK.CFG VCHK.C > VCHK.LOG
b:\bin\bcc @CODEC.CFG CODEC.C > CODEC.LOG
b:\bin\bcc @CODEC.CFG D6.C > D6.LOG
b:\bin\bcc @VCOD.CFG VCOD.C > VCOD.LOG
b:\bin\bcc @BTVFILE.CFG BTVFILE.C > BTVFILE.LOG
b:\bin\bcc @VBTV.CFG VBTV.C > VBTV.LOG
b:\bin\bcc @RANDOM.CFG -S RANDOM.C > RANDOM.LOG
b:\bin\tasm /ml RANDOM.ASM,RANDOM.OBJ >> RANDOM.LOG
b:\bin\bcc @MEMORY.CFG MEMORY.C > MEMORY.LOG
b:\bin\bcc @MEMORY.CFG D7.C > D7.LOG
b:\bin\bcc @LOGFILE.CFG LOGFILE.C > LOGFILE.LOG
b:\bin\bcc @LOGFILE.CFG D8.C > D8.LOG
b:\bin\bcc @GAMEBASE.CFG GAMEBASE.C > GAMEBASE.LOG
b:\bin\bcc @VBAS.CFG VBAS.C > VBAS.LOG
b:\bin\bcc @GAME.CFG GAME.C > GAME.LOG
b:\bin\bcc @GAME.CFG D9.C > D9.LOG
b:\bin\bcc @VGAM.CFG VGAM.C > VGAM.LOG
b:\bin\bcc @USERFLAG.CFG USERFLAG.C > USERFLAG.LOG
b:\bin\bcc @PREFS.CFG PREFS.C > PREFS.LOG
b:\bin\bcc @PREFS.CFG D10.C > D10.LOG
b:\bin\bcc @VPRF.CFG VPRF.C > VPRF.LOG
b:\bin\bcc @CHANNEL.CFG CHANNEL.C > CHANNEL.LOG
b:\bin\bcc @SCORES.CFG SCORES.C > SCORES.LOG
b:\bin\bcc @SCORES.CFG D11.C > D11.LOG
b:\bin\bcc @VSCO.CFG VSCO.C > VSCO.LOG
b:\bin\bcc @TEXTUTIL.CFG TEXTUTIL.C > TEXTUTIL.LOG
b:\bin\bcc @TEXTUTIL.CFG D12.C > D12.LOG
b:\bin\bcc @CONFIG.CFG CONFIG.C > CONFIG.LOG
b:\bin\bcc @CONFIG.CFG D13.C > D13.LOG
b:\bin\bcc @FTRIV.CFG FTRIV.C > FTRIV.LOG
b:\bin\bcc @FTRIV.CFG D14.C > D14.LOG
b:\bin\implib FWMSG.LIB FW_MSG.DEF > FWMSG.LOG
b:\bin\implib FWQSERV.LIB FW_QSERV.DEF > FWQSERV.LOG
b:\bin\implib FWACT.LIB FW_ACT.DEF > FWACT.LOG
b:\bin\implib GALIMP.LIB MAJORBBS.DEF > GALIMP.LOG
b:\bin\implib GSBLIMP.LIB GALGSBL.DEF > GSBLIMP.LOG
b:\bin\tlink @BUILD.LNK > LINK.LOG
if errorlevel 1 goto failed
echo 0 > LINK.RC
goto done
:failed
echo 1 > LINK.RC
:done
exit
