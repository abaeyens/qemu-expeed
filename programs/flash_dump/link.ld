ENTRY(_start)
SECTIONS
{
    . = 0xd04c0000;
    .text : {
        KEEP(*(.text.start))
        KEEP(*(.text.entry))
        *(.text*)
        *(.rodata*)
    }
    .data : { *(.data*) }
    .bss  : { *(.bss*) *(COMMON) }
    ASSERT(SIZEOF(.data) == 0, "flash_dump must have no .data")
    ASSERT(SIZEOF(.bss) == 0, "flash_dump must have no .bss")
    /DISCARD/ : { *(.ARM.exidx*) *(.ARM.attributes) *(.comment) *(.note*) }
}
