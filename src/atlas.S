#ifdef __APPLE__
.section __TEXT,__const
.balign 4
.globl _atlas
_atlas:
.incbin "outputs/Rex3DS/src/atlas.bin"
#else
.section .rodata
.balign 4
.global atlas
atlas:
.incbin "src/atlas.bin"
#endif
