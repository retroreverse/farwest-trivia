@echo off
path b:\bin;i:\bin
WGSMSX FWMSG.MSG nul FWMSG.H > MSX.LOG
b:\bin\bcc @INC.CFG FW_CFG.CPP > FW_CFG.LOG
b:\bin\bcc @INC.CFG FW_FTSTS.CPP > FW_FTSTS.LOG
b:\bin\bcc @INC.CFG FW_TEXT.CPP > FW_TEXT.LOG
b:\bin\bcc @INC.CFG FW_FTHGH.CPP > FW_FTHGH.LOG
b:\bin\bcc @INC.CFG FW_XPREF.CPP > FW_XPREF.LOG
b:\bin\bcc @INC.CFG FW_FTGAM.CPP > FW_FTGAM.LOG
b:\bin\bcc @INC.CFG FW_FTRIV.CPP > FW_FTRIV.LOG
b:\bin\bcc @INC.CFG FW_ALLOC.CPP > FW_ALLOC.LOG
b:\bin\bcc @INC.CFG FW_ACODE.CPP > FW_ACODE.LOG
b:\bin\bcc @INC.CFG FW_BTV.CPP > FW_BTV.LOG
b:\bin\bcc @INC.CFG FW_RND.CPP > FW_RND.LOG
b:\bin\bcc @INC.CFG FW_LOG.CPP > FW_LOG.LOG
b:\bin\bcc @INC.CFG FW_OUT.CPP > FW_OUT.LOG
b:\bin\bcc @INC.CFG FW_GAME.CPP > FW_GAME.LOG
b:\bin\bcc @INC.CFG GTCINFO.CPP > GTCINFO.LOG
b:\bin\implib WGSERVER.LIB WGSERVER.DEF >> IMPLIB.LOG
b:\bin\implib GALGSBL.LIB GALGSBL.DEF >> IMPLIB.LOG
b:\bin\implib FW_QSERV.LIB FW_QSERV.DEF >> IMPLIB.LOG
b:\bin\implib FW_MSG.LIB FW_MSG.DEF >> IMPLIB.LOG
b:\bin\implib FW_ACT.LIB FW_ACT.DEF >> IMPLIB.LOG
i:\bin\tasm /m2 C0WGDLL.ASM > TASM.LOG
b:\bin\tlink @BUILD.LNK > LINK.LOG
if errorlevel 1 goto failed
echo 0 > LINK.RC
goto done
:failed
echo 1 > LINK.RC
:done
exit
