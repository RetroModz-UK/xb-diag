XB-Diag 1.1.1 - RetroModz edition
=================================

Hardware diagnostics for the original Xbox, with the RetroModz look.
Based on XbDiag 1.0.10 by Darkone83 (MIT licence). Keep LICENSE and NOTICE with it when you share it.

xbe\   The program, ready to copy to an Xbox (default.xbe, XbDiag.ver and tex\ together).
       
XB-Diag source 1.1.1.zip   The source, with every change applied. Building it needs the Xbox XDK (RXDK) and Visual Studio.

1.1.1 fixes
- Starts on Xboxes that only accept retail-format programs (the original is debug format).
- Stress tests: hold B for 1 second to stop (Back+A still works). The CPU test only checked the
  controller every 1.5 seconds; it now checks about 8 times a second.
- A controller that briefly drops out is picked up again by itself.

What changed
- XbTheme.cpp / XbThemeAtlas.h / XbThemePlatform.h: the new look. All screens draw through it.
- Tile menu, smooth fonts, button icons, RetroModz logo and dashboard icon, web dashboard colours.
- Named XB-Diag everywhere. File names it reads and writes (XbDiag.set, XbDiag.txt, XbDiag.ver) are unchanged.
- No longer looks for updates on the original author's server. The Update tile is now Exit.
- Screen calibration no longer opens by itself: press Black on the menu.
- If tex\xdfont.dds or tex\xdui.dds is missing, the original drawing is used.

How xbe\default.xbe was made: the original 1.0.10 default.xbe with the same XbTheme.cpp compiled in as an
extra section (.rmz), not a full rebuild of the source. The tests themselves are the original code.
