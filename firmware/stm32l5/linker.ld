ENTRY(Reset_Handler)

MEMORY {
    FLASH (rx) : ORIGIN = 0x08000000, LENGTH=512K
    RAM   (rwx): ORIGIN = 0x20000000, LENGTH=192K
}

_estack = ORIGIN(RAM) + LENGTH(RAM); /*start at top of ram, then grow down*/

SECTIONS
{
    . = ORIGIN(FLASH); /* Start at flash memory */

    .vectors :
    {
        . = ALIGN(512);
        KEEP(*(.vectors))
    } > FLASH

    .text :
    {
        *(.text*) /*Note, every object file usually starts with a .text*/
    } > FLASH 

    .rodata :
    {
        *(.rodata*)
    } > FLASH

    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > FLASH

    _sidata = LOADADDR(.data);

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss*)
        . = ALIGN(4);
        _ebss = .;
    } > RAM

    . = ALIGN(8);
    _end = .;

    _stack_limit = _estack - 0x800;
    /*0x20000000 + 192 KiB = 0x20030000*/

    ASSERT(_end <= _stack_limit, "RAM overflow, there is less than 2 KiB for the stack")
}