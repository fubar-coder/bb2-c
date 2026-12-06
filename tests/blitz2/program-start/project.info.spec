; the icon of a project, PROJECT.info: default tool Blitz2:blitz2, stack size
; 8000 (the Workbench starts the tool with the project icon's stack; the
; program gets the stack of Blitz2:blitz2.info)
w $E310 1                               ; do_Magic, do_Version
fill 44 0                               ; do_Gadget
b 4 0                                   ; do_Type WBPROJECT, pad
l 1 0 0 0 0 0                           ; default tool (the string follows), tool types, x, y, drawer data, tool window
l 8000                                  ; do_StackSize
l 14                                    ; the default tool: length with the 0 byte
s "Blitz2:blitz2"
b 0
