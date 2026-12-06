; the icon of a tool, Blitz2:blitz2.info: the DiskObject (workbench/workbench.h)
; of icon.library with the stack size 20000, which blitz2 reads at do_StackSize
w $E310 1                               ; do_Magic, do_Version
fill 44 0                               ; do_Gadget
b 3 0                                   ; do_Type WBTOOL, pad
l 0 0 0 0 0 0                           ; default tool, tool types, x, y, drawer data, tool window
l 20000                                 ; do_StackSize
