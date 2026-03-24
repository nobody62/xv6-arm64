OUTPUT_ARCH( "aarch64" )

SECTIONS
{
  . = 0x0;
  
  /* 确保代码段开始于页面起始 */
  .text : {
    *(.text .text.*)
  }

  /* 建议：将只读数据也进行页面对齐，防止和代码段混在一起产生复杂的权限问题 */
  . = ALIGN(0x1000); 
  .rodata : {
    *(.srodata .srodata.*)
    *(.rodata .rodata.*)
  }

  /* 核心：在 Data 段之前强制开启新页面 */
  . = ALIGN(0x1000);
  .data : {
    *(.sdata .sdata.*)
    *(.data .data.*)
  }

  .bss : {
    *(.sbss .sbss.*)
    *(.bss .bss.*)
  }

  . = ALIGN(0x1000); /* 确保 end 也是页面对齐的 */
  PROVIDE(end = .);
}