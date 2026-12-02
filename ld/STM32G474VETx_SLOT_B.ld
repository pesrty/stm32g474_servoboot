/* STM32G474VET3 App Slot B (Bank 2) Linker Script: 0x0804 0000 ~ 0x0807 FFFF (224 KB, Page 128..255) */
ENTRY(Reset_Handler)

_estack = ORIGIN(RAM) + LENGTH(RAM);

MEMORY
{
  VECTORS (rx) : ORIGIN = 0x08040000, LENGTH = 0x200
  META    (r)  : ORIGIN = 0x08040200, LENGTH = 0x20
  FLASH   (rx) : ORIGIN = 0x08040220, LENGTH = 224K - 0x220
  RAM     (xrw): ORIGIN = 0x20000000, LENGTH = 128K
}

SECTIONS
{
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector))
    . = 0x200;
  } >VECTORS

  /* Fixed 32-Byte AppFirmwareMeta_t at 0x0804 0200 ~ 0x0804 021F */
  .app_meta :
  {
    KEEP(*(.app_meta))
    . = 0x20;
  } >META

  /* Pure Firmware Code starts at offset 0x220 (0x0804 0220) */
  .text :
  {
    . = ALIGN(4);
    *(.text)
    *(.text*)
    *(.rodata)
    *(.rodata*)
    . = ALIGN(8);
    _etext = .;
  } >FLASH

  _sidata = LOADADDR(.data);
  .data :
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data)
    *(.data*)
    . = ALIGN(8);
    _edata = .;
  } >RAM AT> FLASH

  .bss :
  {
    . = ALIGN(4);
    _sbss = .;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
  } >RAM
}
