; Blitz2:blitz2.info with the stack size 30000: the broken input of the test
; wb-project, which expects the program to get 20000
w $E310 1                               ; do_Magic, do_Version
fill 44 0                               ; do_Gadget
b 3 0                                   ; do_Type WBTOOL, pad
l 0 0 0 0 0 0                           ; default tool, tool types, x, y, drawer data, tool window
l 30000                                 ; do_StackSize
