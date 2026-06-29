/*First time code*/
ENTRY(_start)

PHDRS
{
    text   PT_LOAD FLAGS(5); /* R-X */
    rodata PT_LOAD FLAGS(4); /* R-- */
    data   PT_LOAD FLAGS(6); /* RW- */
}

SECTIONS
{
    . = 1M; /* Standard load address for Multiboot */

    .text : {
        *(.multiboot) /* Header must come first */
        *(.text)
    } :text

    . = ALIGN(4K);
    .rodata : {
        *(.rodata)
    } :rodata

    . = ALIGN(4K);
    .data   : {
        *(.data)
    } :data

    .bss    : { 
        *(COMMON)
        *(.bss) 
    } :data
}
/*First time code*/