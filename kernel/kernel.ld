OUTPUT_ARCH( "aarch64" )
ENTRY( _entry )

/* 定义内核在高位的起始虚拟地址 */
BASE_VADDR = 0xFFFFFF8040080000;

SECTIONS
{
  /* 设置当前虚拟地址计数器 (.) */
  . = BASE_VADDR;

  /* AT 指定物理加载地址 (LMA) */
  .text : AT(0x40080000) {
    *(.text._entry)
    *(.text .text.*)
    . = ALIGN(0x1000);
    PROVIDE(etext = .);
  }

  .rodata : {
    . = ALIGN(16);
    *(.rodata .rodata.*)
  }

  .data : {
    . = ALIGN(16);
    *(.data .data.*)
  }

  .bss : {
    . = ALIGN(16);
    __bss_start = .;
    *(.bss .bss.*)
    *(COMMON)
    . = ALIGN(16);
    __bss_end = .;
  }

  . = ALIGN(0x1000);
  PROVIDE(end = .);
}